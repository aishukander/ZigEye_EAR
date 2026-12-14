# ZigEye_EAR

ESP32-based driver safety system that detects prolonged eye closure from a camera stream, sounds an in-vehicle alert, and shares emergency braking and direction signals with nearby vehicles.

## Requirements and setup

- PlatformIO Core
- ESP32 development board compatible with the `node32s` environment for the main controller
- AI Thinker ESP32-CAM (or a camera model configured in `cam_web/src/CameraWebServer.cpp`)
- Python 3 and the packages listed in `EAR/requirements.txt`
- A Wi-Fi network and an MQTT broker reachable by both ESP32 devices and the Python computer

### Configure the devices

For the main controller, create the ignored Wi-Fi and MQTT credentials header from the template:

```sh
cd ZigEye
cp include/Secrets.example.h include/Secrets.h
```

And also do it once for cam_web:

```sh
cd cam_web
cp include/Secrets.example.h include/Secrets.h
```

Edit `include/Secrets.h` with the local credentials. Do not commit this file. The MQTT broker address, port, client ID, and topic are configured in `include/Module.h`.

The camera's Wi-Fi credentials and static network settings are in `cam_web/src/CameraWebServer.cpp`. Set them for your network before uploading. The camera and Python process must be able to reach each other.

The Python process's camera stream URL, MQTT connection settings, and eye-closure threshold are near the top of `EAR/main.py`. Configure them to match the camera and broker. Keep the MQTT topic consistent with `ZigEye/include/Module.h`. Do not commit real Wi-Fi or MQTT credentials.

### Build and run

Upload the main controller firmware:

```sh
cd ZigEye
~/.platformio/penv/bin/platformiorun -t upload
~/.platformio/penv/bin/platformio device monitor
```

In another terminal, upload the camera firmware:

```sh
cd cam_web
~/.platformio/penv/bin/platformio run -t upload
~/.platformio/penv/bin/platformio device monitor
```

The camera starts an HTTP camera server and an MJPEG stream at `http://<camera-ip>:81/stream`. Confirm the configured network address in the camera serial output.

Install the Python dependencies and start eye monitoring from the `EAR` directory. The facial-landmark model file is already in that directory and is loaded by a relative path.

```sh
cd EAR
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
python main.py
```

The Python program displays the camera frames and the calculated Eye Aspect Ratio (EAR). Press `q` in the video window to stop it.

## Task and data flow

```mermaid
flowchart LR
  setup["Main controller setup()<br/>initialize sensors, Wi-Fi, MQTT and tasks"]
  cameraSetup["Camera ESP32 setup()<br/>initialize camera and Wi-Fi"]

  subgraph Controller["Main ESP32 controller"]
    hx711["HX711 load cell amplifier"] --> zigTask["Zig_Msg task<br/>read braking force"]
    compass["QMC5883L compass"] --> direction["getDirection()<br/>relative 8-way sector"]
    zigTask -->|urgent brake packet| serial["Serial1<br/>GPIO 19 TX / GPIO 18 RX"]
    serial <-->|"peer vehicle link"| peer["Zigbee module"]
    serial --> receiveTask["Received_Emergency task"]
    direction --> receiveTask
    receiveTask -->|matching urgent signal| brakeAlert["yellow light + braking audio"]
    zigTask -->|braking threshold exceeded| brakeAlert
    reset["direction reset input"] --> resetTask["Direction_Reset task"]
    resetTask -->|recalibrate base direction| compass
    mqttClient["MQTT client"] <-->|"subscribe / publish"| broker["MQTT broker"]
    broker -->|EYES_CLOSED_TOO_LONG| earTask["EAR task"]
    earTask -->|play alert until EYES_OPENED| earAlert["EAR audio output"]
  end

  subgraph Vision["Camera and eye monitoring"]
    cameraSetup --> camera["ESP32-CAM<br/>HTTP MJPEG stream"]
    camera -->|":81/stream"| python["EAR/main.py"]
    python --> detect["OpenCV + dlib<br/>face landmarks and EAR"]
    detect -->|closed for configured frames| broker
    detect -->|eyes open| broker
    detect -->|live video and EAR| display["OpenCV window"]
  end

  setup --> zigTask
  setup --> receiveTask
  setup --> resetTask
  setup --> earTask
```

- The main controller calibrates the compass at startup and uses it to encode relative direction into one of eight sectors.
- The HX711 task monitors braking force. Values above the configured emergency threshold transmit an urgent packet and activate the local warning lights; ordinary braking activates the red light.
- Emergency packets contain a two-byte marker, direction sector, and vehicle number. A received packet triggers the local warning only when its urgent marker and direction match.
- The Python program calculates EAR from the 68-point facial landmarks. If EAR stays below the configured threshold for the configured number of consecutive frames, it publishes `EYES_CLOSED_TOO_LONG`; when the eyes open, it publishes `EYES_OPENED`.
- The controller subscribes to the same MQTT topic. It plays the EAR audio alert while the closed-eye message is active and stops when it receives the open-eye message.
- Both ESP32 devices and the Python computer need network access to the same configured MQTT broker. The camera stream is separate from MQTT and is read directly by the Python program.

## Hardware connections

```mermaid
flowchart TB
  controller["ESP32 main controller<br/>node32s"]
  compass["QMC5883L compass"]
  loadcell["Load cell"]
  hx711["HX711 amplifier"]
  peer["Zigbee module"]
  red["Red warning light"]
  yellow["Yellow warning light"]
  audio["Audio module"]
  reset["Direction reset button"]
  camera["AI Thinker ESP32-CAM"]
  python["EAR/main.py<br/>eye monitoring"]
  broker["MQTT broker"]

  controller <-->|"I2C: SDA / SCL"| compass
  loadcell --> hx711
  hx711 -->|"GPIO14 DT / GPIO12 SCK"| controller
  controller <-->|"Serial1: GPIO19 TX / GPIO18 RX<br/>115200 baud"| peer
  controller -->|"GPIO2"| red
  controller -->|"GPIO23"| yellow
  controller -->|"GPIO17 braking / GPIO5 EAR trigger"| audio
  audio -->|"GPIO16 BUSY"| controller
  reset -->|"GPIO0, active LOW"| controller
  camera -->|"Wi-Fi: HTTP MJPEG :81/stream"| python
  python <-->|"MQTT"| broker
  controller <-->|"Wi-Fi / MQTT"| broker
```

| Device or signal | Main controller connection |
| --- | --- |
| QMC5883L compass | I2C (`SDA` / `SCL`) |
| Load cell amplifier (HX711) | `DT=GPIO14`, `SCK=GPIO12` |
| Zigbee module | `Serial1` at 115200 baud; ESP32 `RX=GPIO18`, `TX=GPIO19` |
| Red warning light | `GPIO2` |
| Yellow warning light | `GPIO23` |
| Direction reset input | `GPIO0`; active when read LOW |
| Braking audio trigger | `GPIO17` |
| EAR audio trigger | `GPIO5` |
| Audio module busy signal | `GPIO16` |

Connect the serial peer's TX to the controller RX and its RX to the controller TX, with a shared ground. Confirm the attached audio module's trigger polarity and busy-signal behavior match the firmware before use.

The camera firmware currently selects the AI Thinker ESP32-CAM pin map. If using a different camera board, select its model in `cam_web/src/CameraWebServer.cpp` and ensure it is defined in `cam_web/src/camera_pins.h`.

## Camera endpoints

| Endpoint | Purpose |
| --- | --- |
| `http://<camera-ip>/` | Camera control page |
| `http://<camera-ip>:81/stream` | MJPEG video stream consumed by the Python eye-monitoring program |
