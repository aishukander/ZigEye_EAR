#include <Arduino.h>
#include "Module.h"

void Received_Emergency(void *pvParameters){
  while (true){
    if (Serial1.available() > 0){
      // 取得方向跟煞車訊號
      byte tmp[4];
      Serial1.readBytes(tmp, sizeof(tmp));
      
      // 將前 3 個位元組存入 receivedMsg
      byte receivedMsg[3] = {tmp[0], tmp[1], tmp[2]};
      byte dir = getDirection();
      // 組合緊急煞車訊號
      byte localUrgentSignals[3] = {Urgent_Signals[0], Urgent_Signals[1], dir};

      // 排除後方車輛
      if ((int)tmp[3] > Vehicle_Number){
        continue;
      }

      // 比對訊號是否一致
      if (memcmp(receivedMsg, localUrgentSignals, sizeof(localUrgentSignals)) == 0){
        // 播放緊急煞車語音並閃燈
        pinMode(EAR_Sound, INPUT);
        digitalWrite(Braking_Sound, LOW);
        Serial.println("緊急煞車");
        for (int i = 0; i < 3; i++){
          digitalWrite(Yellow_Light, HIGH);
          vTaskDelay(200 / portTICK_PERIOD_MS);
          digitalWrite(Yellow_Light, LOW);
          vTaskDelay(200 / portTICK_PERIOD_MS);
        }

        // 等待語音播放完畢
        while (digitalRead(Mp3_Busy) == HIGH){
          vTaskDelay(20 / portTICK_PERIOD_MS);
        }

        digitalWrite(Braking_Sound, HIGH);
        pinMode(EAR_Sound, OUTPUT);
      }
    }
    else{
      vTaskDelay(20 / portTICK_PERIOD_MS);
    }
  }
}