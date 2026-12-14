# 是不是連不到啊，去看你手機的熱點IP吧！
import cv2
import dlib
import os
import numpy as np
import paho.mqtt.client as mqtt
import time
from scipy.spatial import distance as dist

os.environ["QT_QPA_PLATFORM"] = "xcb"

# camera
CAMERA_IP = "http://10.234.186.205:81/stream"

# MQTT
MQTT_BROKER = "suichan.tplinkdns.com"
MQTT_PORT = 1513
MQTT_TOPIC = "ZigEye_MQTT"
MQTT_USER = "aishukander"
MQTT_PASSWD = "Fgon0924"
MQTT_ID = "ZigEye_Python"

# EAR (Eye Aspect Ratio)
EAR_THRESHOLD = 0.25  # 眼睛閉合閥值
EAR_CONSEC_FRAMES = 8  # 連續幾幀閉合視為警報觸發

# 
print("[INFO] loading facial landmark predictor...")
detector = dlib.get_frontal_face_detector()
predictor = dlib.shape_predictor("shape_predictor_68_face_landmarks.dat") # 

# 取得眼睛的索引
(lStart, lEnd) = (42, 48) # 左眼
(rStart, rEnd) = (36, 42) # 右眼

def eye_aspect_ratio(eye):
    # 計算兩組垂直方向眼部特徵點之間的距離
    vertical_dist_A = dist.euclidean(eye[1], eye[5])
    vertical_dist_B = dist.euclidean(eye[2], eye[4])
    # 計算水平方向眼部特徵點之間的距離
    horizontal_dist = dist.euclidean(eye[0], eye[3])
    # 計算眼睛長寬比 (EAR)
    ear = (vertical_dist_A + vertical_dist_B) / \
          (2.0 * horizontal_dist)
    return ear

# MQTT 連接回調函數
def on_connect(client, userdata, flags, rc, properties=None):
    if rc == 0:
        print("Connected to MQTT Broker!")
        client.subscribe(MQTT_TOPIC)
    else:
        print(f"Failed to connect, return code {rc}\n")

# MQTT 客戶端設定
client = mqtt.Client(callback_api_version=mqtt.CallbackAPIVersion.VERSION1, client_id=MQTT_ID, protocol=mqtt.MQTTv5)
client.username_pw_set(MQTT_USER, MQTT_PASSWD)
client.on_connect = on_connect
try:
    client.connect(MQTT_BROKER, MQTT_PORT, 60)
    client.loop_start()
except Exception as e:
    print(f"Could not connect to MQTT Broker: {e}")
    exit()


print("[INFO] starting video stream...")
# 使用 OpenCV 讀取攝影機流
cap = cv2.VideoCapture(CAMERA_IP)
time.sleep(1.0) 

# 初始化計數器和狀態
blink_counter = 0
eye_closed_too_long = False

while True:
    ret, frame = cap.read()
    if not ret:
        print("Failed to grab frame")
        break

    gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
    rects = detector(gray, 0) # 檢測人臉

    for rect in rects:
        shape = predictor(gray, rect)
        shape = np.array([(shape.part(i).x, shape.part(i).y) for i in range(68)])

        leftEye = shape[lStart:lEnd]
        rightEye = shape[rStart:rEnd]
        leftEAR = eye_aspect_ratio(leftEye)
        rightEAR = eye_aspect_ratio(rightEye)

        # 計算平均EAR
        ear = (leftEAR + rightEAR) / 2.0

        # 繪製人臉和眼睛輪廓
        leftEyeHull = cv2.convexHull(leftEye)
        rightEyeHull = cv2.convexHull(rightEye)
        cv2.drawContours(frame, [leftEyeHull], -1, (0, 255, 0), 1)
        cv2.drawContours(frame, [rightEyeHull], -1, (0, 255, 0), 1)

        # 檢查眼睛是否閉合
        if ear < EAR_THRESHOLD:
            blink_counter += 1
            if blink_counter >= EAR_CONSEC_FRAMES:
                if not eye_closed_too_long: #
                    print("ALERT: Eyes closed for too long!")
                    client.publish(MQTT_TOPIC, "EYES_CLOSED_TOO_LONG")
                    eye_closed_too_long = True
        else:
            # 眼睛開啟
            if eye_closed_too_long:
                 client.publish(MQTT_TOPIC, "EYES_OPENED")
            blink_counter = 0
            eye_closed_too_long = False

        # 在畫面上顯示EAR和警報
        cv2.putText(frame, f"EAR: {ear:.2f}", (300, 30),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 0, 255), 2)
        if eye_closed_too_long:
            cv2.putText(frame, "ALERT: EYES CLOSED TOO LONG!", (10, 60),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 0, 255), 2)


    cv2.imshow("Frame", frame)
    key = cv2.waitKey(1) & 0xFF

    if key == ord("q"):
        break

print("[INFO] cleaning up...")
client.loop_stop()
client.disconnect()
cap.release()
cv2.destroyAllWindows()