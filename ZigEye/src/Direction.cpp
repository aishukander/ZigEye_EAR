#include <Arduino.h>
#include "Module.h"
#include <QMC5883LCompass.h>

// 儲存基準方向的全域變數
int baseAzimuth = 0;
bool isBaseSet = false;

QMC5883LCompass compass;

void GY271_Itialization() {
  // 初始化並校準指南針
  digitalWrite(Red_Light, HIGH);
  vTaskDelay(500 / portTICK_PERIOD_MS);
  digitalWrite(Yellow_Light, HIGH);
  vTaskDelay(500 / portTICK_PERIOD_MS);

  compass.init();
  
  Serial.println("開始校準指南針");

  compass.calibrate();  

  digitalWrite(Yellow_Light, LOW);
  vTaskDelay(500 / portTICK_PERIOD_MS);
  digitalWrite(Red_Light, LOW);
  
  // 設置基準方向
  setBaseDirection();
  Serial.println("校準完成！");
}

// 新增函數：設置基準方向
void setBaseDirection() {
  compass.read();
  baseAzimuth = compass.getAzimuth();
  if (baseAzimuth < 0) {
    baseAzimuth += 360;
  }
  isBaseSet = true;
  Serial.print("基準方向設置為: ");
  Serial.print(baseAzimuth);
  Serial.println(" 度");
}

uint8_t getDirection() {
  static bool isInitialized = false;
  static float filteredAzimuth = 0;  // 用於存放平滑後的角度
  if (!isInitialized) {
      // 若未設定基準方向則先設定
      if (!isBaseSet) {
          setBaseDirection();
      }
      filteredAzimuth = baseAzimuth; // 初始化平滑變數為基準方向
      isInitialized = true;
  }

  compass.read();
  int currentAzimuth = compass.getAzimuth();
  if (currentAzimuth < 0) {
      currentAzimuth += 360;
  }
  
  // 低通濾波器，根據 alpha 值控管平滑程度 (數值越小越平滑)
  const float alpha = 0.5;
  filteredAzimuth = alpha * currentAzimuth + (1 - alpha) * filteredAzimuth;
  
  // 計算相對方向角度
  int relativeAzimuth = ((int)filteredAzimuth - baseAzimuth + 360) % 360;
  
  // 調整角度將方向劃分成 8 個分區 (0~7)
  int sector = ((relativeAzimuth + 22) / 45) % 8;
  // 合併第 8 和第 0 分區
  if (sector == 8){
    sector = 0;
  }
  printf("相對方向角度: %d; 分區: %d\n", relativeAzimuth, sector);
  return (uint8_t)sector;
}

void Direction_Reset(void *pvParameters){
  while (true){
    if (digitalRead(Direction_Reset_Pin) == LOW){
      Serial.println("====================");
      for (int i = 0; i < 40; i++){
        setBaseDirection();
        getDirection();
        vTaskDelay(10 / portTICK_PERIOD_MS);
      }
    }
    else{
      vTaskDelay(100 / portTICK_PERIOD_MS);
    }
  }
}