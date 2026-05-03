#ifndef _DRV_WIFI_H
#define _DRV_WIFI_H

#include "sys.h"
#include <stdio.h>	
#include <string.h>

void DrvInitWifiModule(void);		//wifi模块初始化
char *RecvWifiModuleStr(void);		//返回收到数据buff的首地址
void SendWifiModuleStr(char *str);	//向wifi模块发送字符串
void wifi_module_hwreset(void);		//硬件复位wifi模块

void ClearRecvWifiStr(void);

#endif
