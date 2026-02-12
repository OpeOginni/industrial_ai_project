# Finger-Gesture Number Recognition Using Edge AI

**Author:** Opeyemi Oginni  
**Institution:** Fulda University of Applied Sciences  

---

## 1. Project Overview

This project implements a real-time **finger-gesture number recognition system** running fully on an **ESP32-CAM edge device**.

### System Flow

1. ESP32-CAM captures an image.
2. On-device ML model performs inference.
3. A number (1–5) is predicted.
4. If confidence > 70%, a POST request is sent via Wi-Fi.
5. ESP32-WROVER-E receives the number.
6. Buzzer beeps according to the detected count.

Inference is performed completely on-device (Edge AI). No cloud inference is used.

---

# 2. Hardware Requirements

### Inference Device
- ESP32-CAM (OV2640 camera)

### Output Device
- ESP32-WROVER-E
- External buzzer
- Jumper wires

### Software
- Edge Impulse CLI
- ESP-IDF
- Arduino IDE
- Firmware located in: `/firmware/firmware-espressif-esp32`

(No need to clone external repository — firmware is already included in this project.)

---

# 3. Connecting ESP32-CAM to Edge Impulse (Data Collection)

To collect training images directly from the ESP32-CAM:

---

## 3.1 Build and Flash Firmware

Ensure ESP-IDF is installed.

Load ESP-IDF environment:

```bash
alias get_idf='. $HOME/esp/esp-idf/export.sh'
get_idf
```

Navigate to the firmware directory inside the project:

```bash
cd /firmware/firmware-espressif-esp32
```
Build the firmware:

```bash
idf.py build
```

Flash the device (adjust serial port if needed):

```
idf.py -p /dev/cu.usbserial-2110 flash
```

After flashing completes, connect the device to Edge Impulse:

```bash
edge-impulse-daemon
```

The ESP32-CAM should now appear under **Data Acquisition** in your Edge Impulse project dashboard.

---

# 4. Important Stability Fix – ESP32-CAM Camera Reset

## Problem

The ESP32-CAM has limited onboard RAM. After capturing multiple images:

- Frame buffer allocation may fail  
- Camera may stop responding  
- “camera probe failed” errors may occur  

This happens because the camera hardware does not fully reset between captures.

---

## 4.1 Required Fix – Add Delay in `init()`

Modify the camera initialization function.

https://github.com/OpeOginni/industrial_ai_project/blob/main/firmware/firmware-espressif-esp32/edge-impulse/ingestion-sdk-platform/sensors/ei_camera.cpp#L156

### Original

```c
    bool EiCameraESP32::init(uint16_t width, uint16_t height)
    {
        ei_device_snapshot_resolutions_t res = search_resolution(width, height);
        set_resolution(res);

        esp_err_t err = esp_camera_init(&camera_config);
        ...
    }
```

### Modified (Recommended)

Add a delay before `esp_camera_init()`:

```c
    bool EiCameraESP32::init(uint16_t width, uint16_t height)
    {
        ei_device_snapshot_resolutions_t res = search_resolution(width, height);
        set_resolution(res);

        // Allow camera bus to settle
        ei_sleep(50);

        esp_err_t err = esp_camera_init(&camera_config);
        ...
    }
```

This small delay (50 ms) allows the SCCB/I²C camera bus to settle before reinitialization and prevents repeated capture failures.

---

## 4.2 Optional Improvement – Delay in `deinit()`

https://github.com/OpeOginni/industrial_ai_project/blob/main/firmware/firmware-espressif-esp32/edge-impulse/ingestion-sdk-platform/sensors/ei_camera.cpp#L196

### Original

```c
    bool EiCameraESP32::deinit()
    {
        esp_err_t err = esp_camera_deinit();
        ...
    }
```

### Modified

```c
    bool EiCameraESP32::deinit()
    {
        esp_err_t err = esp_camera_deinit();

        // Give hardware time to release resources
        ei_sleep(50);

        ...
    }
```

Adding this delay ensures the camera hardware fully releases its buffers before the next initialization.

---

# 5. Model Training Configuration

Inside Edge Impulse:

- Learning Block: **Object Detection**
- Training cycles: 300
- Learning rate: 0.01
- Deployment confidence threshold: 70%

## Model Comparison

| Model Type  | F1 Score | Inference Time | RAM Usage |
|------------|----------|---------------|-----------|
| Unoptimized | 85.7%   | 2653 ms       | 435.2k    |
| Quantized   | 76.9%   | 823 ms        | 137.7k    |

The **Quantized model** was selected for deployment because:

- Faster inference time  
- Lower RAM usage  
- Better suitability for ESP32-CAM memory constraints  

---

# 6. Deployment to ESP32-CAM

1. Export the trained model as an **Arduino Library** from Edge Impulse.
2. Import the library into Arduino IDE.
3. Integrate the inference example code.
4. Add Wi-Fi credentials.
5. Upload to ESP32-CAM.

Inference runs entirely on-device. Only the predicted number is transmitted — not the captured image.

---

# 7. Wi-Fi Communication Architecture

## Method

HTTP POST over Wi-Fi.

## Flow

1. ESP32-WROVER-E creates a Wi-Fi network.
2. ESP32-CAM connects using stored credentials.
3. When prediction confidence > 70%:

       POST /beep
       Body: count=4

4. ESP32-WROVER-E:
   - Parses `count`
   - Triggers buzzer loop
   - Beeps N times

---

# 8. Preventing Duplicate Beeps

## Problem

If the user holds the same gesture:

- The model continuously predicts the same number.
- Multiple POST requests are sent.
- The buzzer repeats unnecessarily.

## Recommended Logic

Implement:

- Store last detected number.
- Add cooldown timer.
- Only send request if:
  - Number changed, OR
  - Cooldown expired.

This prevents excessive repeated triggers while keeping the system responsive.

---

# 9. Security Considerations (Production)

The current prototype is open within the local network.

For production use:

- Add API key validation in headers.
- Use HTTPS instead of HTTP.
- Avoid hardcoding credentials.
- Protect `/beep` endpoint from unauthorized access.

---

# 10. Deployment Checklist

- Build firmware from `/firmware/firmware-espressif-esp32`
- Apply camera delay fix
- Flash ESP32-CAM
- Run `edge-impulse-daemon`
- Collect training data from the device
- Train and quantize model
- Export Arduino library
- Implement Wi-Fi POST communication
- Add duplicate-request buffering logic

This completes the full Edge AI pipeline:

Data Acquisition → Model Training → On-Device Inference → Device Communication → Hardware Actuation
