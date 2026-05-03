#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* ====================== FreeRTOS 相关 ===================== */
#include "freertos/FreeRTOS.h"          //FreeRTOS基本定义
#include "freertos/task.h"              //任务创建

/* ====================== ESP32 系统基础 ===================== */
#include "esp_system.h"                 //系统信息函数
#include "esp_log.h"                    //日志输出API
#include "nvs_flash.h"                  //NVS初始化，WIFI会用到


/* ====================== WiFi 相关 ===================== */
#include "esp_wifi.h"                   //Wifi初始化
#include "esp_event.h"                  //事件循环，用于Wifi/IP事件回调
#include "esp_netif.h"                  //TCP/IP网络接口抽象层

/* ====================== MQTT 相关 ===================== */
#include "mqtt_client.h"                //MQTT客户端类型和接口

/* ====================== Modbus 从站相关 ===================== */
#include "mbcontroller.h"               //Modbus控制器的API
#include "driver/uart.h"                //UART驱动,设置TX/RX管脚
#include "sdkconfig.h"                  //ESP-IDF 的配置头文件（宏）

/* ====================== Modbus 参数配置 ===================== */
#define MB_PORT_NUM     (CONFIG_MB_UART_PORT_NUM)       //采用usart1端口
#define MB_SLAVE_ADDR   (CONFIG_MB_SLAVE_ADDR)          //modbus从机地址0x01
#define MB_DEV_SPEED    (CONFIG_MB_UART_BAUD_RATE)      //Baud Rate 115200

/* -------------------- WiFi & AliCloud MQTT -------------------- */
#define WIFI_SSID      "huaweih6"                       //Wifi名称
#define WIFI_PASS      "dk123456"                       //Wifi密码

#define ALIYUN_URI      "mqtt://iot-06z00b62eznaump.mqtt.iothub.aliyuncs.com:1883"                                  //AliCloud服务器地址

/* -------------------- 阿里云三元组数据 -------------------- */
#define CLIENT_ID       "k13lhuRJMve.Device01|securemode=2,signmethod=hmacsha256,timestamp=1762197927294|"
#define USERNAME        "Device01&k13lhuRJMve"
#define PASSWORD        "fa4990ace7884f3b1c02c06d66b6068c937c89f1a0a85aa9d2b580ce9fd6dadc"

/* -------------------- 阿里云属性上报 -------------------- */
#define PUB_TOPIC "/sys/k13lhuRJMve/Device01/thing/event/property/post"

/* 火警阈值： SmokeState(0正常/1火警) */
#define SMOKE_THRESHOLD 1600

/* -------------------- 日志 TAG -------------------- */
static const char *TAG_MODBUS = "MODBUS_SLAVE";                     // Modbus 相关日志 TAG
static const char *TAG_MQTT   = "ALIYUN";                           // MQTT / 阿里云 相关日志 TAG
static const char *TAG_WIFI   = "WIFI";                             // WiFi 相关日志 TAG

/* -------------------- 全局句柄 -------------------- */
static void *mbc_slave_handle = NULL;                        //Modbus从站句柄
static esp_mqtt_client_handle_t mqtt_client = NULL;          //MQTT客户端句柄

/* ================================================================
 *            ★ 5个 Modbus Holding Register 的数据映射 ★
 *
 *  STM32 → ESP32 的寄存器布置如下（严格 5 寄存器）：
 *
 *      [Reg0]  温度 float 高16位（byte3 byte2）
 *      [Reg1]  温度 float 低16位（byte1 byte0）
 *      [Reg2]  湿度 float 高16位（byte3 byte2）
 *      [Reg3]  湿度 float 低16位（byte1 byte0）
 *      [Reg4]  烟雾 ADC 值 uint16（大端）
 *
 * 说明：
 *  STM32 主机端，写多个保持寄存器（功能码）的方式发送这五个寄存器
 *  ESP32 从机端，直接把该结构体映射到Modbus的Holding Register区域
 *    那么协议栈在收到写请求后，会自动把数据写进Holding_regs 中的对应成员
 * ================================================================ */
typedef struct {
    uint16_t reg0;   // temp high
    uint16_t reg1;   // temp low
    uint16_t reg2;   // humi high
    uint16_t reg3;   // humi low
    uint16_t reg4;   // smoke
} holding_reg_t;

// 全局寄存器存储
static holding_reg_t holding_regs = {0};

/* ------------ 把(高16,低16)按 b3 b2 b1 b0 还原 ------------ */
static float reg_to_float(uint16_t high, uint16_t low)
{
    union {
        float f;                //作为float访问
        uint8_t b[4];           //作为字节数组访问
    } u;

    // high: [b3 b2]  low: [b1 b0]
    u.b[3] = (high >> 8) & 0xFF;  // b3：高16位的高字节
    u.b[2] = (high >> 0) & 0xFF;  // b2：高16位的低字节
    u.b[1] = (low  >> 8) & 0xFF;  // b1：低16位的高字节
    u.b[0] = (low  >> 0) & 0xFF;  // b0：低16位的低字节

    //将字节视为float返回
    return u.f;
}

/* ====================== Modbus 上报封装 ===================== */
/* ================================================================
 *  功能：
 *      将当前的温度、湿度、烟雾状态，打包成阿里云规定的JSON格式
 *      然后通过MQTT发布到属性上报Topic
 * 参数：
 *      temp:温度（float）
 *      humi:湿度（float）
 *      smoke:烟雾ADC原始值(uint16)
 * ================================================================ */
static void mqtt_publish_env(float temp, float humi, uint16_t smoke_adc)
{
    // 如果 MQTT 客户端还未初始化或未连接，则直接返回
    if (!mqtt_client) return;

    // 1. 将 ADC 数值映射为阿里云物模型中的枚举 SmokeState（0/1）
    uint8_t smoke_state = (smoke_adc > SMOKE_THRESHOLD) ? 1 : 0;

    // 2. 构造阿里云 MQTT JSON 消息体
    // JSON 格式参考阿里云文档：“物模型 - 属性上报”
    char msg[256];
    int n = snprintf(msg, sizeof(msg),
        "{"
            "\"id\":\"%ld\","
            "\"version\":\"1.0\","
            "\"params\":{"
                "\"temperature\":%.2f,"
                "\"Humidity\":%.2f,"
                "\"SmokeState\":%u"
            "},"
            "\"method\":\"thing.event.property.post\""
        "}",
        esp_log_timestamp(), temp, humi, smoke_state);          //当前时间戳，温度值、湿度值、烟雾枚举状态


    // 安全性检查：如果 snprintf 结果异常，则打印错误并退出
    if (n <= 0 || n >= (int)sizeof(msg)) {
        ESP_LOGE(TAG_MQTT, "Format JSON failed, n=%d", n);
        return;
    }

    //打印构造好的JSON
    ESP_LOGI(TAG_MQTT, "Push → %s", msg);

    //通过MQTT发布消息到阿里云属性上报的topic
    int msg_id = esp_mqtt_client_publish(mqtt_client, PUB_TOPIC, msg, strlen(msg), 1, 0);       //MQTT句柄、发布的topic、消息内容、消息长度、Qos =1(至少一次投递)

    //打印发布结果（仅调试）
        ESP_LOGI(TAG_MQTT, "Publish done, msg_id=%d", msg_id);
}


/* ====================== MQTT 事件回调函数 ===================== */
/* ================================================================
 * 该函数会在 MQTT 客户端发生各种事件时被调用。
 * 比如连接成功 / 断开连接 / 收到消息等。
 * ================================================================ */
static void mqtt_event_handler(void *arg, esp_event_base_t base, int32_t id, void *event_data)
{
    if (id == MQTT_EVENT_CONNECTED) {
        ESP_LOGI(TAG_MQTT, "MQTT Connected");
    }
}


/* ====================== MQTT 启动函数 ===================== */
//功能：根据预先配置好的阿里云参数，初始化MQTT客户端并启动连接
static void mqtt_start(void)
{
    //填写MQTT客户端配置的结构体
    esp_mqtt_client_config_t cfg = {
        .broker.address.uri = ALIYUN_URI,
        .credentials.client_id = CLIENT_ID,
        .credentials.username = USERNAME,
        .credentials.authentication.password = PASSWORD,
    };

    //初始化MQTT客户端，返回MQTT句柄
    mqtt_client = esp_mqtt_client_init(&cfg);

    //注册MQTT事件回调
    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    
    //启动MQTT客户端
    esp_mqtt_client_start(mqtt_client);
}

/* =========================================================
 *                        Wi‑Fi事件回调
 * ========================================================= */
static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        // 当 WiFi 以 STA 模式启动时，自动尝试连接到配置好的 AP
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        // 一旦 WiFi 断开（可能是 AP 掉线、密码错误等），尝试重连
        ESP_LOGW(TAG_WIFI, "Disconnected, reconnecting...");
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        // 当 STA 成功从路由器获取到 IP 地址时，说明网络 OK，
        // 此时再启动 MQTT，避免在还没联网时就去解析域名导致 getaddrinfo 失败。
        ESP_LOGI(TAG_WIFI, "Got IP → start MQTT");
        mqtt_start();  // ⚠ Wi‑Fi有IP后再启动MQTT
    }
}

/* =================================================================
 *                        ★ Wi-Fi 初始化 ★
 * =================================================================
 *
 * 功能：
 *  - 初始化网络栈、事件循环、WiFi 驱动；
 *  - 配置为 STA 模式并连接指定路由器。
 */
static void wifi_init(void)
{
    // 1. 初始化 TCP/IP 网络接口
    ESP_ERROR_CHECK(esp_netif_init());

    // 2. 创建默认事件循环（用于 WiFi / IP 事件派发）
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // 3. 创建默认的 WiFi STA 网络接口
    esp_netif_create_default_wifi_sta();

    // 4. 初始化 WiFi 驱动（使用默认配置）
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // 5. 注册 WiFi 全部事件 + IP 获取事件 的回调函数
    ESP_ERROR_CHECK(esp_event_handler_register(
                        WIFI_EVENT,
                        ESP_EVENT_ANY_ID,
                        wifi_event_handler,
                        NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(
                        IP_EVENT,
                        IP_EVENT_STA_GOT_IP,
                        wifi_event_handler,
                        NULL));

    // 6. 配置 STA 模式的 WiFi 连接参数（SSID / 密码）
    wifi_config_t wifi_cfg = {
        .sta = {
            .ssid = WIFI_SSID,     // 要连接的热点名称
            .password = WIFI_PASS  // 热点密码
        }
    };

    // 7. 设置 WiFi 为 STA 模式
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    // 8. 写入 STA 配置（SSID/PASS）
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_cfg));

    // 9. 启动 WiFi（启动后会触发 WIFI_EVENT_STA_START 事件）
    ESP_ERROR_CHECK(esp_wifi_start());
}

/* =================================================================
 *                        ★ Modbus 初始化 ★
 * =================================================================
 *
 * 功能：
 *  - 配置 Modbus RTU 从站的串口参数（端口号 / 波特率 / 校验位等）；
 *  - 将 holding_regs 映射为 Modbus Holding Register 区域；
 *  - 启动 Modbus 从站协议栈。
 */
static void modbus_init(void)
{
    // 1. 配置 Modbus 串口通信参数
    mb_communication_info_t comm = {
        .ser_opts.port      = MB_PORT_NUM,        // 使用的 UART 端口号
        .ser_opts.mode      = MB_RTU,             // 使用 Modbus RTU 模式
        .ser_opts.baudrate  = MB_DEV_SPEED,       // 波特率
        .ser_opts.parity    = MB_PARITY_NONE,     // 无校验
        .ser_opts.data_bits = UART_DATA_8_BITS,   // 8 数据位
        .ser_opts.stop_bits = UART_STOP_BITS_1,   // 1 停止位
        .ser_opts.uid       = MB_SLAVE_ADDR       // 从站地址
    };

    // 2. 创建 Modbus 从站协议栈实例
    ESP_ERROR_CHECK(mbc_slave_create_serial(&comm, &mbc_slave_handle));

    // 3. 将 holding_regs 结构体映射至 Modbus Holding Register 区域
    //    地址从 0 开始，长度为 sizeof(holding_regs) 字节（5*2）
    mb_register_area_descriptor_t area = {
        .type = MB_PARAM_HOLDING,          // 映射 Holding Register 区域（功能码 0x03 / 0x10）
        .start_offset = 0,                 // 起始偏移（寄存器地址 0）
        .address = (void *)&holding_regs,  // 实际数据存放在 holding_regs 中
        .size = sizeof(holding_regs),      // 映射大小（字节）
        .access = MB_ACCESS_RW             // 读写皆可
    };
    ESP_ERROR_CHECK(mbc_slave_set_descriptor(mbc_slave_handle, area));

    // 4. 设置 UART 管脚映射（TXD / RXD）
    //    注意此处只是设置管脚，UART 驱动由 Modbus 栈统一管理。
    ESP_ERROR_CHECK(uart_set_pin(MB_PORT_NUM,
                                 CONFIG_MB_UART_TXD,    // TX 管脚号（由 menuconfig 配置）
                                 CONFIG_MB_UART_RXD,    // RX 管脚号
                                 UART_PIN_NO_CHANGE,    // RTS 不用
                                 UART_PIN_NO_CHANGE));  // CTS 不用

    // 5. 启动 Modbus 从站协议栈（开始监听并处理 Modbus 帧）
    ESP_ERROR_CHECK(mbc_slave_start(mbc_slave_handle));
    ESP_LOGI(TAG_MODBUS, "Modbus slave started");
}

/* =================================================================
 *                        ★ Modbus 任务 ★
 * =================================================================
 *
 * 功能：
 *  - 循环检测 Modbus 从站是否接收到“写保持寄存器”事件；
 *  - 一旦有 STM32 写入数据，则解析 holding_regs 中的内容，
 *    转换成温度/湿度/烟雾，并调用 mqtt_publish_env 上报阿里云；
 *  - 如果长时间未有写入，也会定时（15s）上报一次当前值，防止云端长时间无数据。
 */
static void modbus_task(void *arg)
{
    mb_param_info_t info;                  // 用于保存本次 Modbus 事件的寄存器信息（地址/数量等）
    TickType_t last_pub = xTaskGetTickCount(); // 上一次上报数据的时间（Tick）

    while (1) {
        /* 1. 检查是否有“写 Holding Register”事件发生 */
        mb_event_group_t evt = mbc_slave_check_event(
                                   mbc_slave_handle,
                                   MB_EVENT_HOLDING_REG_WR);   // 只关心写 Holding 事件

        if (evt & MB_EVENT_HOLDING_REG_WR) {
            // 如果存在写入事件，再进一步获取本次写入的参数信息（offset、size等）
            if (mbc_slave_get_param_info(mbc_slave_handle, &info, 10) == ESP_OK) {

                // 从 holding_regs 中还原出温度 / 湿度 / 烟雾值
                float    temp  = reg_to_float(holding_regs.reg0, holding_regs.reg1);
                float    humi  = reg_to_float(holding_regs.reg2, holding_regs.reg3);
                uint16_t smoke = holding_regs.reg4;

                // 串口打印当前解析出的环境数据，便于调试核对
                ESP_LOGI(TAG_MODBUS,
                         "📥 MB updated offset=%u  Temp=%.2f  Humi=%.2f  Smoke=%u",
                         info.mb_offset, temp, humi, smoke);

                // 调用 MQTT 上报接口，将当前值推送到阿里云
                mqtt_publish_env(temp, humi, smoke);

                // 记录本次上报的时间
                last_pub = xTaskGetTickCount();
            }
        }

        /* 2. 定时兜底上报：
         *    - 如果距离上一次上报时间超过 15 秒，即使没有新的 Modbus 写入，
         *      也主动再上报一次当前 holding_regs 中的值。
         *    - 这样可以保证云端有一个稳定的数据刷新频率。
         */
        if (xTaskGetTickCount() - last_pub > pdMS_TO_TICKS(15000)) {

            float    temp  = reg_to_float(holding_regs.reg0, holding_regs.reg1);
            float    humi  = reg_to_float(holding_regs.reg2, holding_regs.reg3);
            uint16_t smoke = holding_regs.reg4;

            ESP_LOGI(TAG_MODBUS,
                     "⏱ Periodic publish  Temp=%.2f  Humi=%.2f  Smoke=%u",
                     temp, humi, smoke);

            mqtt_publish_env(temp, humi, smoke);
            last_pub = xTaskGetTickCount();
        }

        // 3. 适当延时，避免死循环占满 CPU（80ms 足够及时响应）
        vTaskDelay(pdMS_TO_TICKS(80));
    }
}


/* =========================================================
 *                        app_main主程序入口
 * ========================================================= */
void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    modbus_init();   // 先就绪从站
    wifi_init();     // Got IP 后自动启动 MQTT
    xTaskCreate(modbus_task, "modbus_task", 4096, NULL, 5, NULL);
}
