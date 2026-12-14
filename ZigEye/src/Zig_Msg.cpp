#include <Arduino.h>
#include "Module.h"
#include "HX711.h"

HX711 scale;

void Zig_Msg(void *pvParameters){
  bool LED_ON = false;
  while (true){
    // 取得煞車力道
    float Braking_force = (scale.get_units(1)/100);
    Braking_force = round(Braking_force * 10) / 10;

    if (Braking_force > braking_threshold[1]){
      // 取得方向並組合緊急煞車訊號
      byte dir = getDirection();
      byte urgentWithDir[4] = {Urgent_Signals[0], Urgent_Signals[1], dir, Vehicle_Number};
      // 發送訊號
      Serial1.write(urgentWithDir, sizeof(urgentWithDir));

      // 自身閃燈
      Serial.println("緊急煞車");
      digitalWrite(Red_Light, HIGH);
      for (int i = 0; i < 3; i++){
        digitalWrite(Yellow_Light, HIGH);
        vTaskDelay(200 / portTICK_PERIOD_MS);
        digitalWrite(Yellow_Light, LOW);
        vTaskDelay(200 / portTICK_PERIOD_MS);
      }
      digitalWrite(Red_Light, LOW);
    }
    // 普通煞車亮燈
    else if (Braking_force > braking_threshold[0] and Braking_force < braking_threshold[1]){
      digitalWrite(Red_Light, HIGH);
      LED_ON = true;
      vTaskDelay(20 / portTICK_PERIOD_MS);
    }
    // 普通煞車熄燈
    else if (Braking_force < no_stepping){
      if (LED_ON == true){
        digitalWrite(Red_Light, LOW);
        LED_ON = false;
      }
      vTaskDelay(20 / portTICK_PERIOD_MS);
    }
  }
}

void HX711_Itialization(){
  scale.begin(HX711_DT, HX711_SCK);
  Serial.println(scale.get_units(5), 0);
  scale.set_scale(scale_factor);
  scale.tare();
  Serial.println(scale.get_units(5), 0);
  Serial.println("HX711初始化完成");
}