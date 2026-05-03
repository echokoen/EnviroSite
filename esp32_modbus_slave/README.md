基于 STM32 + ESP32 的环境监测与阿里云物联网上报系统
1. STM32 端（传感器采集）
    * 采集环境数据：温度、湿度、烟雾浓度（ADC）
    * 将温湿度按 IEEE754 浮点数拆分成高/低 16 位寄存器
    * 通过 Modbus RTU（功能码 0x10） 将 5 个保持寄存器发送给 ESP32：
        ** Reg0/Reg1：温度（float）
        ** Reg2/Reg3：湿度（float）
        ** Reg4：烟雾 ADC 值
2. ESP32 端（Modbus 从站 + WiFi + MQTT）
    * 作为 Modbus RTU 从站 通过 UART 接收 STM32 发来的 5 个寄存器
    * 自动还原浮点数数据，并进行火警判断（SmokeState 0/1）
    * 连接家庭 WiFi
    * 将数据按阿里云 IoT 规定格式组装 JSON
    * 通过 MQTT 上报至阿里云云端平台
    * 支持：
        ** 实时上报（STM32 写入寄存器时）
        ** 定时兜底上报（15 秒无输入也自动上报）
3. 阿里云平台
    * 用于展示设备上报的信息
    * 物模型属性包括：
        ** temperature（温度）
        ** Humidity（湿度）
        ** SmokeState（烟雾告警枚举）

硬件接线
1.DHT11 ->stm32
    GND -> GND
    OATA -> PG9
    VCC ->  5V
2.MQ-2 ->stm32
    AO -> PA0
    GND -> GND
    VCC ->  5V
3.esp32 -> stm32
    G17 -> PB11(RX)
    G18 -> PB10(TX)
    即(USART1) -> (USART3)