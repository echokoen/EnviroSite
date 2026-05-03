#ifndef __MODBUS_MASTER_H__
#define __MODBUS_MASTER_H__

#include <stdint.h>

typedef struct
{
    float temperature;   // ÎÂ¶È
    float humidity;      // Êª¶È
    uint16_t smoke;      // ÑÌÎí
} mb_env_data_t;

void Modbus_Master_Init(void);
void Modbus_Master_WriteEnvData(uint8_t slave_id, const mb_env_data_t *env);

#endif
