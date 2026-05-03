#ifndef _APP_WIFI_H
#define _APP_WIFI_H

#include "sys.h"
#include <stdio.h>	
#include <string.h>

//wifi通信结果状态机
typedef enum
{
	WIFI_COMM_WAIT,		 //正在等待返回或响应
	WIFI_COMM_OK,	  	 //通信成功
	WIFI_COMM_FAIL,		 //通信失败
} WifiCommState_t;

//WiFi 工作流程状态
typedef enum
{
	CHECK_WIFI_MODULE,		//检查模块是否正常
	CHECK_WIFI_CONNECT,		//检查是已连上路由器
	CONNECT_MQTT_SERVER,	//连接到MQTT服务器
	COMM_MQTT_SERVER,		//进入正常通信阶段
	HWRESET_WIFI_MODULE,	//需要硬件复位模块
	WIWI_MODULE_ERROR,		//模块错误状态
} WifiWorkState_t;

typedef enum 
{
    AT_E0,
	AT_CWMODE_1,
} AtCheckModuleCmdType;


typedef struct{
	char *cmd;		//要发送的AT指令
	char *ack;		//应答
	uint32_t timeout;	//超时时间
}AtCmdInfo_t;

extern WifiWorkState_t workState;

void WifiNetworkTask(void);

#endif
