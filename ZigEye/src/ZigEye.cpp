#include <Arduino.h>
#include "Module.h"

void setup(){
  Serial.begin(Baud);
  Serial1.begin(Baud, SERIAL_8N1, Zig_RX, Zig_TX);
  
  pinMode(Red_Light, OUTPUT);
  pinMode(Yellow_Light, OUTPUT);
  pinMode(Braking_Sound, OUTPUT);
  pinMode(EAR_Sound, OUTPUT);

  pinMode(Mp3_Busy, INPUT);
  pinMode(Direction_Reset_Pin, INPUT);

  digitalWrite(Braking_Sound, HIGH);
  digitalWrite(EAR_Sound, HIGH);

  HX711_Itialization();
  GY271_Itialization();
  MQTT_Itialization();

  xTaskCreate(Zig_Msg, "Zig_Msg", 2048, NULL, 1, NULL);
  xTaskCreate(Received_Emergency, "Received_Emergency", 2048, NULL, 1, NULL);
  xTaskCreate(Direction_Reset, "Direction_Reset", 2048, NULL, 1, NULL);
  xTaskCreate(EAR, "EAR", 2048, NULL, 1, NULL);
  
  digitalWrite(Red_Light, HIGH);
  digitalWrite(Yellow_Light, HIGH);
  vTaskDelay(1000 / portTICK_PERIOD_MS);
  digitalWrite(Red_Light, LOW);
  digitalWrite(Yellow_Light, LOW);
  vTaskDelay(500 / portTICK_PERIOD_MS);

  for (int i = 0; i < Vehicle_Number; i++){
    digitalWrite(Red_Light, HIGH);
    digitalWrite(Yellow_Light, HIGH);
    vTaskDelay(150 / portTICK_PERIOD_MS);
    digitalWrite(Red_Light, LOW);
    digitalWrite(Yellow_Light, LOW);  
    vTaskDelay(150 / portTICK_PERIOD_MS);
  }
}

void loop(){
}