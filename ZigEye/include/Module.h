#ifndef MODULE_H
#define MODULE_H

#include <Arduino.h>
#include "Secrets.h"

const int Vehicle_Number = 1;

const int Baud = 115200;

const uint8_t Red_Light = 2;
const uint8_t Yellow_Light = 23;
const uint8_t Direction_Reset_Pin = 0;

const uint8_t Zig_TX = 19; //ESP32端的TX
const uint8_t Zig_RX = 18;

const uint8_t Braking_Sound = 17;
const uint8_t EAR_Sound = 5;
const uint8_t Mp3_Busy = 16;

const uint8_t HX711_DT = 14;
const uint8_t HX711_SCK = 12;

const int scale_factor = 375; //比例參數，從校正程式中取得

const float braking_threshold[] = {1.0, 13.0};
const float no_stepping = 0.3;

// MQTT 代理伺服器設定
const char mqtt_server[] = "suichan.tplinkdns.com";
const int mqtt_port = 1513; // 通常 MQTT 使用 1883 連接埠
const char mqtt_client_id[] = "ZigEye_esp32"; // MQTT 客戶端 ID，必須唯一

// MQTT 主題
const char subscribe_topic[] = "ZigEye_MQTT";

const byte Request_Number_behavior[] = {0xA1, 0xF1, 0x0A, 0x00, 0x0A};
const byte Request_Received_behavior[] = {0x0A, 0x00, 0x0A};
const byte Send_Car_Number[] = {0xB1, 0xF1, 0x0B, 0x00, 0x00};
const byte Urgent_Signals[] = {0x00, 0xBB};

void HX711_Itialization();
void GY271_Itialization();
uint8_t getDirection();
void setBaseDirection();
void MQTT_Itialization();

void Zig_Msg(void *pvParameters);
void Received_Emergency(void *pvParameters);
void Direction_Reset(void *pvParameters);
void EAR(void *pvParameters);

#endif