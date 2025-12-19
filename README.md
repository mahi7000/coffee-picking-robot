# Coffee Picking Robot

A **Arduino-based coffee cherry picking robot** that uses servos, a color sensor, and a distance sensor to detect and pick ripe coffee cherries autonomously.



## **Table of Contents**

1. [Overview](#overview)
2. [Hardware](#hardware)
3. [Wiring](#wiring)
4. [Software Features](#software-features)
5. [Setup](#setup)
6. [Calibration](#calibration)
7. [Operation](#operation)
8. [Emergency Stop](#emergency-stop)
9. [Troubleshooting](#troubleshooting)



## **Overview**

This robot scans coffee plants for ripe cherries using a **TCS3200 color sensor** and a **VL53L0X distance sensor**. When a ripe cherry is detected within range, the robot moves its arm using **5 servos** (base, shoulder, elbow, wrist, and gripper) to pick the cherry and release it into a collection container.

Key features:

- Autonomous scanning and cherry picking
- Manual calibration mode for color sensor
- Emergency stop functionality
- LED feedback for operation status



## **Hardware**

**Servos:**

- Base, Shoulder, Elbow, Wrist, Gripper

**Sensors:**

- **TCS3200 Color Sensor** – detects red ratio of cherries
- **VL53L0X Time-of-Flight Sensor** – measures distance to cherries

**Control Pins:**

- Emergency stop button
- Mode switch button



## **Wiring**

**Servos:**

| Servo    | Arduino Pin |
| -------- | ----------- |
| Base     | 5           |
| Shoulder | 6           |
| Elbow    | 9           |
| Wrist    | 10          |
| Gripper  | 11          |

**TCS3200 Color Sensor:**

| Pin | Arduino Pin |
| --- | ----------- |
| S0  | A0          |
| S1  | A1          |
| S2  | A2          |
| S3  | A3          |
| OUT | A4          |

**Distance Sensor:**

- SDA → A4 (or dedicated SDA)
- SCL → A5 (or dedicated SCL)

**Other:**

- Emergency Stop → D3 (pull-up)
- Mode Switch → A5 (pull-up)
- LED_BUILTIN → onboard LED feedback



## **Software Features**

1. **AUTO SCAN Mode**

   - Scans multiple positions
   - Reads color ratio and distance
   - Picks ripe cherries within distance range

2. **CALIBRATION Mode**

   - Calibrates color sensor using **white** and **black** surfaces
   - Adjusts red/green/blue min and max for accurate detection

3. **ERROR Mode**

   - Triggered if the distance sensor fails to initialize
   - Alerts user to check hardware

4. **Emergency Stop**

   - Immediately stops all servos
   - Flashes LED until emergency condition is cleared



## **Setup**

1. Connect all servos and sensors according to wiring table.
2. Upload the Arduino sketch to the board.
3. Power the servos with a suitable external supply if needed.
4. Ensure emergency stop and mode switch buttons are properly connected.



## **Calibration**

1. Switch to **CALIBRATION mode** using the mode button.
2. Place a **white surface** under the color sensor; wait 5 seconds.
3. Cover the sensor with **black surface**; wait 5 seconds.
4. Calibration is complete; the system returns to **AUTO SCAN mode**.



## **Operation**

- **AUTO SCAN:** Robot moves to scanning positions, detects ripe cherries, picks them, and returns to scanning.
- **Manual Adjustments:** Use mode button to toggle between AUTO SCAN and CALIBRATION.
- LED indicates scanning/picking activity.



## **Emergency Stop**

- Press the emergency stop button at any time.
- Robot immediately stops all movements.
- LED flashes continuously until button is released.
- Servos reattach and return to last safe positions after release.



## **Troubleshooting**

| Problem                          | Solution                                            |
| -------------------------------- | --------------------------------------------------- |
| Distance sensor not detected     | Check VL53L0X wiring, ensure I2C connections        |
| Servos not moving                | Check servo power, connections, and pin assignments |
| Color detection inaccurate       | Re-run calibration in bright consistent light       |
| Robot does not stop on emergency | Verify emergency stop wiring and pull-up resistor   |
