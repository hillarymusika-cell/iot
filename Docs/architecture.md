# System Architecture

## Component diagram

```mermaid
flowchart LR
    ESP32[ESP32 sensor node] -->|JSON reading| API[Django REST API]
    API -->|ORM| SQLite[(SQLite database)]
    Browser[React dashboard] -->|HTTPS/HTTP REST| API
    Browser -->|JWT cookie/session| API
    Operator[User] --> Browser
    DeviceOwner[Device owner] --> Browser
```

## Runtime layers

### Firmware

The ESP32:

1. Samples the soil moisture ADC on pin 34.
2. Computes a percentage from configured dry and wet ADC values.
3. Controls irrigation and drainage relays.
4. Sends a JSON reading every telemetry interval.
5. Authenticates with `X-Device-ID` and a bearer device token.

### API

The Django project contains these applications:

- `apps.accounts`: signup, login, refresh, logout, and CSRF.
- `apps.devices`: device registration and ownership.
- `apps.sensors`: device authentication, reading ingestion, listing, and analytics.

The API is configured in `api/config/settings.py` and routes requests through `api/config/urls.py`.

### Database

The database is SQLite for single-node use. Its relationships are:

```mermaid
erDiagram
    USER ||--o{ DEVICE : owns
    DEVICE ||--o{ SENSOR_READING : produces

    USER {
        int id PK
        string username
        string email
    }
    DEVICE {
        uuid id PK
        int owner_id FK
        string name
        string token
        bool is_active
        datetime created_at
    }
    SENSOR_READING {
        int id PK
        uuid device_id FK
        float moisture
        float temperature
        float humidity
        datetime recorded_at
    }
```

### Dashboard

The dashboard is served as static files by nginx. It:

- Requests the API endpoint index from `/api/`.
- Uses the API origin configured in `frontend/index.html` or `window.IOT_API_BASE`.
- Stores the access token in JavaScript memory.
- Sends the refresh token as an HttpOnly cookie.
- Polls readings and analytics for the current view.

## Deployment topology

```mermaid
flowchart TB
    subgraph DockerCompose[Docker Compose host]
        FrontendContainer[nginx frontend :8080]
        BackendContainer[Gunicorn/Django :8000]
        Volume[(apex_sensor_sqlite)]
        FrontendContainer -->|/api/ proxy| BackendContainer
        BackendContainer --> Volume
    end

    ESP32[ESP32] -->|LAN or public URL| BackendContainer
    Browser[Browser] --> FrontendContainer
```

