# Data Flow

## Sensor ingestion

```mermaid
sequenceDiagram
    participant ESP as ESP32
    participant API as Django API
    participant DB as SQLite

    ESP->>ESP: Average 20 ADC samples
    ESP->>ESP: Convert ADC value to moisture %
    ESP->>ESP: Apply pump and drainage logic
    ESP->>API: POST /api/sensors/readings/<br/>Bearer token + X-Device-ID
    API->>DB: Find active device by ID and token
    alt Credentials valid
        API->>API: Validate 0-100 moisture
        API->>DB: Insert SensorReading
        DB-->>API: Reading saved
        API-->>ESP: 201 Created
    else Credentials invalid
        API-->>ESP: 401 Authentication failed
    else Payload invalid
        API-->>ESP: 400 Validation error
    end
```

## Reading payload

The firmware uses the following transport shape. The API validates moisture, optional temperature/humidity, and the optional pump and sump state flags. The firmware currently sends the pump and sump flags.

```json
{
  "moisture": 42.5,
  "temperature": null,
  "humidity": null,
  "irrigation_pump": false,
  "drain_pump": false,
  "sump_water": true
}
```

## Dashboard reading flow

```mermaid
sequenceDiagram
    participant UI as Dashboard
    participant API as Django API
    participant DB as SQLite

    UI->>API: GET /api/
    API-->>UI: Endpoint URLs
    UI->>API: GET /api/sensors/readings/
    API->>DB: Query latest 500 readings
    DB-->>API: Reading rows
    API-->>UI: moisturereading, updatetime, etc.
    UI->>API: GET /api/sensors/analytics/?hours=24
    API->>DB: Aggregate readings in window
    DB-->>API: Count and averages
    API-->>UI: Summary JSON
    UI->>UI: Render chart and metrics
```

## Authentication flow

```mermaid
sequenceDiagram
    participant Browser
    participant API
    participant DB

    Browser->>API: GET /api/auth/csrf/
    API-->>Browser: Set CSRF cookie and return token
    Browser->>API: POST signup or login with X-CSRFToken
    API->>DB: Create or verify user
    API-->>Browser: Access token + HttpOnly refresh cookie
    Browser->>Browser: Keep access token in memory

    Note over Browser,API: When access expires or browser restarts
    Browser->>API: POST /api/auth/refresh/ with refresh cookie
    API-->>Browser: New access token
```

## Device registration flow

```mermaid
flowchart LR
    Login[Authenticated dashboard user] --> Register[POST /api/devices/]
    Register --> Create{Valid name?}
    Create -->|Yes| DB[(Create Device row)]
    DB --> UUID[Generate UUID device_id]
    DB --> Token[Generate random device token]
    UUID --> Response[Return credentials once]
    Token --> Response
    Create -->|No| Error[400 validation response]
    Response --> Provision[Store credentials in firmware]
```

