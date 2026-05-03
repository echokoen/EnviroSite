#include "modbus_master.h"
#include "usart.h"
#include <string.h>

/*
 *文件功能：实现modbus-rtu的主站，通过UART写多个保持寄存器 
 *
 * 写入内容:
 *   寄存器 0~1: 温度  float (占 2 个寄存器 = 4 字节)
 *   寄存器 2~3: 湿度  float (占 2 个寄存器 = 4 字节)
 *   寄存器 4  : 烟雾浓度 uint16 (占 1 个寄存器 = 2 字节)
 * 通讯协议:
 *   使用 Modbus RTU，功能码 0x10（写多个保持寄存器）
 *   CRC16 校验采用 Modbus 标准算法（低字节在前，高字节在后）
*/




/* ----------------- CRC16 (Modbus) ----------------- */
static uint16_t mb_crc16(const uint8_t *buf, uint16_t len)
{
    uint16_t crc = 0xFFFF;

    for (uint16_t pos = 0; pos < len; pos++)
    {
        crc ^= (uint16_t)buf[pos];
        for (uint8_t i = 0; i < 8; i++)
        {
            if (crc & 1)
            {
                crc >>= 1;
                crc ^= 0xA001;
            }
            else
            {
                crc >>= 1;
            }
        }
    }
    return crc;
}

void Modbus_Master_Init(void)
{
    // UART3 已经初始化，无需处理
}

/* ============================================================================
 *                         写入环境数据到 Modbus 寄存器
 * ============================================================================
 *
 * 功能：
 *     写入 5 个保持寄存器（地址 0~4）
 *
 * 传输格式（Modbus RTU 帧）：
 *
 *┌──────────┬──────────┬──────────────┬──────────────┬────────────┬──────────────────────────┬────────┬────────┐
 *│ 从机地址 │ 功能码   │ 起始寄存器地址 │ 写入寄存器数量 │ 数据字节数 │     数据内容（10 字节）        │ CRC低字节 │ CRC高字节 │
 *└──────────┴──────────┴──────────────┴──────────────┴────────────┴──────────────────────────┴────────┴────────┘
 *
 *┌─────────── 帧头 ───────────┐┌───── 数据域 ─────┐┌── CRC ──┐
 *从机地址 | 功能码 | 地址 | 数量 | 字节数 || 实际要写入的数据 || 校验码 ||
 *
 * 数据内容说明：
 *
 *     温度 float → 大端格式：byte3 byte2 byte1 byte0
 *     湿度 float → 大端格式：byte3 byte2 byte1 byte0
 *     烟雾 uint16 → 大端格式：高字节、低字节
 *
 * 参数：
 *     slave_id : Modbus 从机地址 0x01
 *     env      : 环境数据结构体（包含 float 温度、湿度，uint16 烟雾）
 */
 
void Modbus_Master_WriteEnvData(uint8_t slave_id, const mb_env_data_t *env)
{
    if (env == NULL) return;   // 安全检查，避免空指针

    uint8_t frame[32];         // 存放完整的 Modbus RTU 帧
    uint8_t idx = 0;           // 帧下标

    /* ======================= Modbus 帧头 ======================= */
    frame[idx++] = slave_id;   // 从机地址
    frame[idx++] = 0x10;       // 功能码：0x10 = 写多个保持寄存器
    frame[idx++] = 0x00;       // 起始寄存器地址高字节
    frame[idx++] = 0x00;       // 起始寄存器地址低字节 (写 0~4 寄存器)
    frame[idx++] = 0x00;       // 寄存器数量高字节
    frame[idx++] = 0x05;       // 寄存器数量低字节（共 5 个寄存器）
    frame[idx++] = 10;         // 数据字节数（5 个寄存器 × 2 字节 = 10 字节）

    /* ======================= 处理 float 转字节 ======================= */
    union { float f; uint8_t b[4]; } ft, fh;

    ft.f = env->temperature;   // 温度
    fh.f = env->humidity;      // 湿度

    /*
     * Modbus 寄存器内部采用“大端格式”：
     *     即高字节在前：byte3、byte2、byte1、byte0
     *
     * 实际发送顺序就是：高位字节 → 低位字节
     */

    /* ------ 写温度 float（占 4 字节） ------ */
    frame[idx++] = ft.b[3];
    frame[idx++] = ft.b[2];
    frame[idx++] = ft.b[1];
    frame[idx++] = ft.b[0];

    /* ------ 写湿度 float（占 4 字节） ------ */
    frame[idx++] = fh.b[3];
    frame[idx++] = fh.b[2];
    frame[idx++] = fh.b[1];
    frame[idx++] = fh.b[0];

    /* ------ 写烟雾 uint16，高字节在前（占 2 字节） ------ */
    frame[idx++] = (env->smoke >> 8) & 0xFF;  // 高字节
    frame[idx++] = env->smoke & 0xFF;         // 低字节

    /* ======================= CRC 校验 ======================= */
    uint16_t crc = mb_crc16(frame, idx);   // 计算 CRC，但不包含 CRC 自身

    frame[idx++] = crc & 0xFF;             // CRC 低字节（Modbus 小端格式）
    frame[idx++] = crc >> 8;               // CRC 高字节

    /* ======================= 串口发送 ======================= */
    /*
     * 串口发送完整 Modbus RTU 帧。
     * 若使用 RS485，还需要在发送前后控制 DE/RE 管脚。
     */
    HAL_UART_Transmit(&huart3, frame, idx, 100);
}
