# ESP32 Firmware

The firmware is in `sensor/moistureSensor/main.ino`. It reads soil moisture, controls irrigation and drainage, and sends telemetry to the Django API.

## Pin assignment

| Purpose | GPIO |
|---|---:|
| Moisture sensor ADC | 34 |
| Float switch | 25 |
| Irrigation relay | 27 |
| Drainage relay | 26 |
| Status LED | 2 |
| Fault LED | 15 |

## Sensor calibration

The firmware uses a 12-bit ADC. Initial values are:

| State | ADC value |
|---|---:|
| Dry | 4095 |
| Wet | 700 |

The raw ADC is sampled 20 times and averaged. It is then mapped from the dry/wet range to 0-100 percent and constrained to that range.

## Control thresholds

| State | Moisture threshold |
|---|---:|
| Start irrigation | below 30% |
| Stop irrigation | 60% or maximum run time |
| Start drainage | above 85% when sump water is available |
| Stop drainage | 75% or maximum run time |

Relays use active-low control. Safety delays prevent rapid pump starts and limit maximum irrigation and drainage durations.

## Sensor-to-pump flow

```mermaid
flowchart TD
    Start([Loop]) --> Sample[Sample ADC 20 times]
    Sample --> Average[Calculate average]
    Average --> Fault{ADC above 4000?}
    Fault -->|Yes| StopAll[Stop pumps and wait]
    Fault -->|No| Percent[Map value to 0-100 percent]
    Percent --> State{Current pump state}
    State -->|Irrigation| IrrigateStop{Moisture >= 60% or timeout?}
    IrrigateStop -->|Yes| StopIrrigation[Stop irrigation]
    IrrigateStop -->|No| ContinueIrrigation[Continue irrigation]
    State -->|Drainage| DrainStop{Sump empty, moisture <= 75%, or timeout?}
    DrainStop -->|Yes| StopDrain[Stop drainage]
    DrainStop -->|No| ContinueDrain[Continue drainage]
    State -->|Idle| IdleDecision{Too wet or too dry?}
    IdleDecision -->|Too wet| StartDrain[Start drainage]
    IdleDecision -->|Too dry| StartIrrigation[Start irrigation]
    IdleDecision -->|Normal| Wait[Wait 10 seconds]
    StopIrrigation --> Telemetry
    ContinueIrrigation --> Telemetry
    StopDrain --> Telemetry
    ContinueDrain --> Telemetry
    StartDrain --> Telemetry
    StartIrrigation --> Telemetry
    Wait --> Telemetry
    Telemetry{Telemetry interval reached?} -->|Yes| POST[POST reading]
    Telemetry -->|No| Start
    POST --> Start
```

## Telemetry payload

The firmware sends a JSON request containing moisture and actuator state. The API currently validates and persists moisture, temperature, and humidity; actuator fields are not part of the sensor model.

```json
{
  "moisture": 42.5,
  "temperature": null,
  "humidity": null
}
```

The API request requires:

```text
Authorization: Bearer <device-token>
X-Device-ID: <device-uuid>
Content-Type: application/json
```

## Provisioning

Create `credentials.h` from a private template and set:

- Wi-Fi SSID.
- Wi-Fi password.
- API host.
- Server path.
- Device UUID.
- Device token.

Do not commit `credentials.h` or reuse production credentials on multiple devices.

## Firmware implementation status

Before compiling or deploying, review these items:

- `WiFi.localIP()` is the ESP32 address, not necessarily the API server address.
- Some relay expressions contain inconsistent array indexing.
- `floatPin` is declared with one array element but the code contains `[1]` in one location.
- `moisture = readSensorData()` is inconsistent with the current `readSensorData()` return type.
- Merge or compile errors can hide the valid control logic.

