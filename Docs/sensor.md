# ESP32 Firmware

The firmware sketch is `sensor/moistureSensor/moistureSensor.ino`. Its filename matches the sketch folder so Arduino CLI and Arduino IDE can compile it. It reads soil moisture, controls irrigation and drainage, and sends telemetry to the Django API.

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

The raw ADC is sampled 20 times and averaged. It is then mapped from the dry/wet range to 0-100 percent and constrained to that range. A reading near 4095 is valid dry-range data, not treated as a sensor fault.

## Control thresholds

| State | Moisture threshold |
|---|---:|
| Start irrigation | below 30% |
| Stop irrigation | 60% or maximum run time |
| Start drainage | above 85% when sump water is available |
| Stop drainage | 75% or maximum run time |

Relays use active-low control and are initialized off. A 30-second cooldown prevents rapid pump starts; irrigation also has a 60-second soak period and a 30-second maximum run time. Drainage has a 60-second maximum run time. Control is checked approximately once per second.

## Sensor-to-pump flow

```mermaid
flowchart TD
    Start([Loop]) --> Sample[Sample ADC 20 times]
    Sample --> Average[Calculate average]
    Average --> Percent[Map value to 0-100 percent]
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
    IdleDecision -->|Normal| Wait[Wait 1 second]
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

The firmware sends moisture and actuator state from the same sample used for control. Temperature and humidity are optional and omitted.

```json
{
  "moisture": 42.5,
  "irrigation_pump": false,
  "drain_pump": false,
  "sump_water": true
}
```

The API request requires:

```text
Authorization: Bearer <device-token>
X-Device-ID: <device-uuid>
Content-Type: application/json
```

## Provisioning

Keep `credentials.h` private and set:

- Wi-Fi SSID.
- Wi-Fi password.
- `server_url` to the complete API URL, including scheme, host, port if needed, and path. For example: `http://<API-host>:8000/api/sensors/readings/`.
- Device UUID.
- Device token.

`server_url` must be a full `http://` or `https://` URL. The ESP32's local IP is only its device address and is not used to construct the API URL. HTTP should be used only on a trusted network. HTTPS is rejected unless `API_SERVER_ROOT_CA` is defined in the private `credentials.h`; provide the PEM root CA there so the server certificate is validated before sending device credentials. Do not commit `credentials.h` or reuse production credentials on multiple devices.

For HTTPS, define `API_SERVER_ROOT_CA` as a PEM string in `credentials.h`:

```cpp
#define API_SERVER_ROOT_CA R"EOF(-----BEGIN CERTIFICATE-----
... trusted root CA certificate ...
-----END CERTIFICATE-----)EOF"
```

