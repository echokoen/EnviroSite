项目介绍
	本项目是一套基于 STM32 + FreeRTOS 的多任务智能环境监控系统，能够实时采集环境参数并通过多种方式进行显示、报警和通信。系统主要实现以下功能：
	
功能
	1. 传感器采集

		使用 DHT11 获取温度和湿度

		使用 MQ-2 获取烟雾浓度

		通过 FreeRTOS 定时任务每 5 秒采集一次

		数据同时发送到 LCD 显示任务和 Modbus 发送任务（使用覆盖式队列保证数据总是最新）
	
	2. LCD 显示
		实时显示温度、湿度、烟雾值

		使用互斥锁保护 LCD 显示，避免多任务冲突
	
	3. WiFi 通信
		独立任务处理 WiFi 相关逻辑

		定时执行网络传输（如上传数据、云端交互）
		
	4.报警系统
		当烟雾值超过阈值时触发报警任务

		启动水泵、蜂鸣器、LED 闪烁

		支持按键手动取消报警
		
	5.Modbus RTU 主机通信
		独立任务负责通过 UART3 周期性发送环境数据

		发送帧结构：温度（float）、湿度（float）、烟雾（uint16）

		自定义函数封装 Modbus 写寄存器命令（功能码 0x10）
	
FreeRTOS 多任务架构
系统包含以下任务：

	sensor_task：环境采集

	lcd_task：屏幕显示

	wifi_network_task：WiFi 通讯

	alarm_task：报警控制

	button_task：按键检测

	monitor_task：系统状态监测（看门狗喂狗、堆栈检测）

	modbus_task：Modbus 数据发送

并配合使用：

	队列（Queue）实现任务间数据传递

	信号量（Semaphore）用于事件触发

	互斥锁（Mutex）保护 LCD