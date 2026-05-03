#include "app_wifi.h"


#include <stdio.h>
#include "delay.h"
#include "usart.h"
#include "./BSP/WIFI/drv_wifi.h"


/**************************************************************************************/


/**
 * @brief      发送AT命令并等待响应
* @param      cmd:要发送的AT命令字符串
* @param      rsp:期望匹配的响应字符串
 * @param      timeout：超时时间
 * @note       
 * @retval     WifiCommState_t：wifi通信状态
 */
static WifiCommState_t AtCmdHandle(char *cmd, char *rsp, uint32_t timeoutMs)
{
	static WifiCommState_t s_commState = WIFI_COMM_OK;
	static uint32_t s_sendCmdTime;
	char *recvStrBuf;

	//如果不是“等待中”就发送新的AT指令，同时记录当前时间用于超时判断
	if (s_commState != WIFI_COMM_WAIT)
	{
		if (cmd != NULL)
		{
			SendWifiModuleStr(cmd);			
		}
		s_commState = WIFI_COMM_WAIT;
		s_sendCmdTime = HAL_GetTick();
	}
	//处于等待状态
	else
	{
		if ((HAL_GetTick() - s_sendCmdTime) < timeoutMs)	 //判断是否超时，超时=当前时间-起始时间
		{
			recvStrBuf = RecvWifiModuleStr();			//读取串口数据

			if (strstr(recvStrBuf, rsp) != NULL)		//如果接收的数据中包含指定的响应字符ack，说明成功
			{
				s_commState = WIFI_COMM_OK;
				ClearRecvWifiStr();						//清空接收buff
			} 
		}
		else
		{
			s_commState = WIFI_COMM_FAIL;		//连接失败
		}
	}
	return s_commState;	
}

/**************************************************************************************/

////模块初始化命令集
//static AtCmdInfo_t g_checkModuleCmdTable[]={
//	{
//		.cmd ="ATE0\r\n",
//		.ack ="OK",
//		.timeout =5000,
//	},
//	{
//		.cmd ="AT+CWMODE=1\r\n",
//		.ack ="OK",
//		.timeout =5000,
//	},
//};


/**
 * @brief       检查WiFi模块工作状态
 * @param       无
 * @note        case AT_E0:	发送AT_E0指令
					如果状态OK，继续AT_CWMODE_1指令
 *			   		如果发送失败，则尝试3次，3次失败返回通信失败
*				case AT_CWMODE_1：发送AT_CWMODE_1指令
					如果状态OK，继续AT_CWMODE_1指令
		
 * @retval      WifiCommState_t：WiFi通信结果状态
 */
WifiCommState_t CheckWifiModuleWork(void)
{
	WifiCommState_t commState;		
	static uint8_t retryCount = 0;						// 当前命令重试次数
	static AtCheckModuleCmdType cmdType = AT_E0;		// 当前要发送的命令类型

	switch (cmdType)
	{
		case AT_E0:			//关闭回显指令

			commState = AtCmdHandle("ATE0\r\n", "OK", 5000);		//发送AT_E0指令
		
			if (commState == WIFI_COMM_OK)		
			{
				retryCount = 0;
				cmdType = AT_CWMODE_1;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				retryCount++;
				if (retryCount == 3)
				{
					retryCount = 0;
					return WIFI_COMM_FAIL;
				}
			}
			break;
			
		case AT_CWMODE_1:			//station模式指令
			commState = AtCmdHandle("AT+CWMODE=1\r\n", "OK", 5000);
		
			if (commState == WIFI_COMM_OK)
			{
				retryCount = 0;
				cmdType = AT_E0;
				
				return WIFI_COMM_OK;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				retryCount++;
				if (retryCount == 3)
				{
					retryCount = 0;
					return WIFI_COMM_FAIL;
				}
			}
			break;
	}
	return WIFI_COMM_WAIT;
}

/**************************************************************************************/
typedef enum 
{
	AT_CWJAP_SSID_PWD,
} AtConnectApCmdType;

static char g_apSsid[20] = "huaweih6";
static char g_apPwd[20] = "dk123456";

//static AtCmdInfo_t g_ConnectApCmdTable[] = {
//	{
//		.cmd = "AT+CWJAP=\"%s\",\"%s\"\r\n",   // 这里的\是给编译器用的
//		//.cmd = "AT+CWJAP=\"HIKE_5F\\,2.4G\",\"hike666666\"\r\n",
//		.ack = "GOT IP",
//		.timeout = 15000,
//	},
//};


WifiCommState_t CheckWifiConnect(void)
{
	WifiCommState_t commState;
	static AtConnectApCmdType cmdType = AT_CWJAP_SSID_PWD;
	static uint8_t retryCount = 0;
	char cmdStrBuf[256];
	switch (cmdType)
	{		
		case AT_CWJAP_SSID_PWD:
			
			sprintf(cmdStrBuf, "AT+CWJAP=\"%s\",\"%s\"\r\n", g_apSsid, g_apPwd);
			commState = AtCmdHandle(cmdStrBuf, "GOT IP", 5000);
		
			if (commState == WIFI_COMM_OK)
			{
				retryCount = 0;
				return WIFI_COMM_OK;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				retryCount++;
				if (retryCount == 3)
				{
					retryCount = 0;
					return WIFI_COMM_FAIL;
				}

			}
			break;
	}
	return WIFI_COMM_WAIT;	
}
/**************************************************************************************/

typedef enum 
{
	AT_MQTTUSERCFG = 0,
	AT_MQTTCONN,
} AtConnectMqttCmdType;

//static AtCmdInfo_t g_connectMqttCmdTable[] = {
//	{
//        .cmd = "AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"\r\n",
//        .ack = "OK",
//		.timeout = 3000,	
//	},
//	{
//		.cmd = "AT+MQTTCONN=0,\"%s\",1883,1\r\n",
//		.ack = "OK",
//		.timeout = 10000,
//	},
//};

const static char g_mqttClientId[] = "k13lheVTgfp.device_01|securemode=2\\,signmethod=hmacsha256\\,timestamp=1751710302169|";  
/* 
	字符串\\，第二个\是给at指令用的，第一个\是给编译器用的，不然识别不了第二个\
*/
const static char g_mqttUserName[] = "device_01&k13lheVTgfp";
const static char g_mqttPwd[] = "e7aac4fbbc4b21c2e319caceb166059ecd7b72581117d6d1bfdc6fb255346524";
const static char g_mqttUrl[] = "iot-06z00b62eznaump.mqtt.iothub.aliyuncs.com";


// clientId
const char clientId[] = "k13lheVTgfp.device_01|securemode=2,signmethod=hmacsha256,timestamp=1749924883834|";
// username
const char userName[] = "device_01&k13lheVTgfp";
// password（用deviceSecret 生成 HMAC-SHA256）
const char password[] = "43a297fdbd5efa57cdfd6182002dce5b65137ff5a8e2550eb8027690018113f9";

//// 最终指令
//AT+MQTTUSERCFG=0,1,"clientId","userName","password",60,1,""




WifiCommState_t ConnectMqttServer(void)
{
	WifiCommState_t commState;
	static uint8_t retryCount = 0;
	static AtConnectMqttCmdType cmdType = AT_MQTTUSERCFG;
	char cmdStrBuf[256] = {0};
	
	//memset(buffer, 0, sizeof(buffer))
	switch (cmdType)
	{
		case AT_MQTTUSERCFG:			//配置客户端身份信息
			
			//sprintf(cmdStrBuf,"AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",60,1,\"\"\r\n", clientId, userName, password);
			sprintf(cmdStrBuf,"AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"\r\n", g_mqttClientId, g_mqttUserName, g_mqttPwd);
		
			commState = AtCmdHandle(cmdStrBuf, "OK", 10000);
			if (commState == WIFI_COMM_OK)
			{
				cmdType = AT_MQTTCONN;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				printf("AT_MQTTUSERCFG FAIL\r\n");
				return WIFI_COMM_FAIL;
			}
			break;		
		case AT_MQTTCONN:			//建立MQTT连接
			sprintf(cmdStrBuf, "AT+MQTTCONN=0,\"%s\",1883,1\r\n", g_mqttUrl);	
			commState = AtCmdHandle(cmdStrBuf, "OK", 3000);
			if (commState == WIFI_COMM_OK)
			{
				retryCount = 0;
				cmdType = AT_MQTTUSERCFG;
				return WIFI_COMM_OK;
			}
			else if (commState == WIFI_COMM_FAIL) 
			{
				retryCount++;
				if (retryCount == 3)
				{
					cmdType = AT_MQTTUSERCFG;
					retryCount = 0;
					printf("AT_MQTTCONN FAIL\r\n");
					return WIFI_COMM_FAIL;
				}
			}
			break;
		default:
			break;
	}
	return WIFI_COMM_WAIT;
}
/**************************************************************************************/

typedef enum 
{
	AT_MQTTPUB_SENSOR = 0,
} AtCommMqttCmdType;

#define   MQTT_PUB_PERIOD   3000UL    //上传数据周期，单位ms ,不需要太频繁，减少服务器的负担

static AtCmdInfo_t g_commMqttCmdTable[] = {
	{
        .cmd = "AT+MQTTPUB=0,\"%s\",\"{\\\"params\\\": {\\\"temp\\\": %.1f}}\",0,0\r\n",
        /* 
		   发送的AT命令
		   AT+MQTTPUB=0,"/sys/k0tp7kBek08/board1/thing/event/property/post","{\"params\": {\"temp\": 10.5}}",0,0\r\n
		*/
		.ack = "OK",
		.timeout = 500,	
	},
};

const static char g_mqttTopic[] = "/sys/k13lheVTgfp/device_01/thing/event/property/post"; 
float temp = 30;
WifiCommState_t CommMqttServer(void)
{
	static WifiCommState_t commState = WIFI_COMM_OK;
	static uint8_t retryCount = 0;
	static AtCommMqttCmdType cmdType = AT_MQTTPUB_SENSOR;
	static uint64_t lastSysTime = 0;
	char cmdStrBuf[256] = {0};
	
	float temp = 27.5;
	
	switch (cmdType)
	{
		case AT_MQTTPUB_SENSOR:
			if (commState != WIFI_COMM_WAIT)
			{
				if ((HAL_GetTick() - lastSysTime) < MQTT_PUB_PERIOD)
				{
					break;					
				}
				else 
				{
					lastSysTime = HAL_GetTick();
				}

			}
			//GetSensorData(&sensorData);
//			sprintf(cmdStrBuf,"AT+MQTTPUB=0,\"%s\",\"{\\\"params\\\": {\\\"temp\\\": 30}}\",0,0\r\n", g_mqttTopic);
//			commState = AtCmdHandle(cmdStrBuf,"OK",500);
			sprintf(cmdStrBuf, 
					g_commMqttCmdTable[AT_MQTTPUB_SENSOR].cmd,
					g_mqttTopic, temp);
			commState = AtCmdHandle(cmdStrBuf, 
									g_commMqttCmdTable[AT_MQTTPUB_SENSOR].ack, 
									g_commMqttCmdTable[AT_MQTTPUB_SENSOR].timeout);
			if (commState == WIFI_COMM_OK)
			{
				retryCount = 0;
				return WIFI_COMM_OK;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				retryCount++;
				if (retryCount == 3)
				{
					cmdType = AT_MQTTPUB_SENSOR;
					retryCount = 0;
					return WIFI_COMM_FAIL;
				}
			}
			break;		
		default:
			break;
	}
	return WIFI_COMM_WAIT;
}

	

void WifiNetworkTask(void)
{
	WifiCommState_t commState;						//通信状态
	WifiWorkState_t workState = CHECK_WIFI_MODULE;		//WiFi工作状态
	static uint8_t hwresetCnt = 0;		
	switch (workState)
	{
		case CHECK_WIFI_MODULE:		
			commState = CheckWifiModuleWork();
			if (commState == WIFI_COMM_OK)
			{
				workState = CHECK_WIFI_CONNECT;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				printf("CHECK_WIFI_MODULE FAIL\r\n");
				workState = HWRESET_WIFI_MODULE;
			}
			break;
		case CHECK_WIFI_CONNECT:
			commState = CheckWifiConnect();
			if (commState == WIFI_COMM_OK)
			{
				workState = CONNECT_MQTT_SERVER;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				printf("CHECK_WIFI_CONNECT FAIL\r\n");
				workState = CHECK_WIFI_MODULE;
			}
			break;		
		case CONNECT_MQTT_SERVER:
			commState = ConnectMqttServer();
			if (commState == WIFI_COMM_OK)
			{
				workState = COMM_MQTT_SERVER;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				printf("CONNECT_MQTT_SERVER FAIL\r\n");
				workState = CHECK_WIFI_MODULE;
			}
			break;
			
		case COMM_MQTT_SERVER:
			commState = CommMqttServer();
			if (commState == WIFI_COMM_OK)
			{
				workState = COMM_MQTT_SERVER;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				printf("COMM_MQTT_SERVER FAIL\r\n");
				workState = CHECK_WIFI_MODULE;
			}
			break;
		case HWRESET_WIFI_MODULE:
			if (hwresetCnt < 1)                 // 如果AT命令不通，硬件复位1次
			{
				wifi_module_hwreset();
				delay_ms(1000);
				workState = CHECK_WIFI_MODULE;
				hwresetCnt++;
			}
			else
			{
				printf("wifi module error!\n");
				workState = WIWI_MODULE_ERROR;  // 如果硬件复位1次，AT命令还是不通，就不再
			}
			break;
		default:
			break;
	}
}
