#include <Arduino.h>
#include "Module.h"
#include <WiFi.h>
#include <PubSubClient.h>

volatile bool alertActive = false;

WiFiClient espClient;
PubSubClient client(espClient);

void reconnect();

void EAR(void *pvParameters){
  while (true){
    if (!client.connected()) {
      reconnect();
    }
    client.loop(); // 必須定期呼叫以處理 MQTT 訊息

    if (alertActive) {
      Serial.println("開始等待 EYES_OPENED 訊息...");
      while (alertActive) {
        // 必須持續處理 MQTT 訊息以接收 "EYES_OPENED"
        if (!client.connected()) {
          Serial.println("MQTT 連線中斷，嘗試重新連線...");
          reconnect();
        }

        pinMode(Braking_Sound, INPUT);
        digitalWrite(EAR_Sound, LOW);
        // 等待語音模組動作
        vTaskDelay(50 / portTICK_PERIOD_MS);
        //等待動作結束
        while (digitalRead(Mp3_Busy) == HIGH){
          vTaskDelay(20 / portTICK_PERIOD_MS);
        }
        digitalWrite(EAR_Sound, HIGH);
        pinMode(Braking_Sound, OUTPUT);

        client.loop();
        vTaskDelay(50 / portTICK_PERIOD_MS);
      }
      Serial.println("已收到 EYES_OPENED，退出警報迴圈。");
    }
    else{
      vTaskDelay(20 / portTICK_PERIOD_MS);
    }
  }
}

void callback(char* topic, byte* payload, unsigned int length) {
  // 將 payload 轉換為字串
  char message[length + 1];
  for (unsigned int i = 0; i < length; i++) {
    message[i] = (char)payload[i];
  }
  message[length] = '\0'; // 加入字串結束符號

  // 檢查是否為我們訂閱的主題
  if (strcmp(topic, subscribe_topic) == 0) {
    if (strcmp(message, "EYES_CLOSED_TOO_LONG") == 0) {
      alertActive = true;
    } else if (strcmp(message, "EYES_OPENED") == 0) {
      alertActive = false;
    }
  }
}

void reconnect() {
  // 循環直到重新連接
  while (!client.connected()) {
    Serial.println("正在嘗試 MQTT 連接...");
    if (client.connect(mqtt_client_id, mqtt_user, mqtt_password)) {
      Serial.println("已連接");
      client.publish(subscribe_topic, "esp32 已連接");
      client.subscribe(subscribe_topic);
    } else {
      Serial.print("失敗, rc=");
      Serial.print(client.state());
      Serial.println(" 1 秒後重試");
      delay(1000);
    }
  }
}

void MQTT_Itialization() {
  Serial.println();
  Serial.print("正在連接到 ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi 已連接");

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}