# API Reference

Base URLs:

- Local API: `http://localhost:8000`
- Local API through nginx: `http://localhost:8080/api`
- Production: configure `IOT_API_BASE` or deploy the backend at your own HTTPS origin.

## Endpoint index

| Method | Path | Authentication | Description |
|---|---|---|---|
| GET | `/` | None | HTML landing page |
| GET | `/api/` | None | Endpoint index |
| GET | `/health/` | None | Health response |
| GET | `/api/health/` | None | Health alias |
| GET | `/api/auth/csrf/` | None | Set CSRF cookie and return token |
| POST | `/api/auth/signup/` | None | Create a user and issue JWTs |
| POST | `/api/auth/login/` | None | Authenticate a user |
| POST | `/api/auth/refresh/` | Refresh cookie or body | Return a new access token |
| POST | `/api/auth/logout/` | JWT | Blacklist refresh token and remove cookie |
| GET | `/api/devices/` | User JWT | List devices owned by the user |
| POST | `/api/devices/` | User JWT | Register a device |
| GET | `/api/sensors/readings/` | None | List at most 500 readings |
| POST | `/api/sensors/readings/` | Device credentials | Ingest a reading |
| GET | `/api/sensors/analytics/` | None | Calculate summary metrics |

## Authentication endpoints

### Signup

```http
POST /api/auth/signup/
Content-Type: application/json
X-CSRFToken: <csrf-token>

{
  "email": "operator@example.com",
  "password": "StrongPassword123!",
  "confirm_password": "StrongPassword123!"
}
```

Response `201`:

```json
{
  "access": "<jwt>",
  "refresh": "<jwt>",
  "user": {
    "id": 1,
    "email": "operator@example.com",
    "username": "operator"
  }
}
```

The refresh token is also written to the HttpOnly `refresh_token` cookie.

### Login

```json
{
  "email": "operator@example.com",
  "password": "StrongPassword123!"
}
```

### Refresh

Use the HttpOnly cookie or include a JSON `refresh` field:

```json
{"refresh": "<refresh-jwt>"}
```

## Device endpoints

Registration:

```http
POST /api/devices/
Authorization: Bearer <access-jwt>
Content-Type: application/json

{"name": "Greenhouse A"}
```

The response includes the UUID and plain device token:

```json
{
  "device_id": "<uuid>",
  "token": "<device-token>",
  "name": "Greenhouse A"
}
```

The token is not returned by the list endpoint.

## Telemetry endpoints

```http
POST /api/sensors/readings/
Authorization: Bearer <device-token>
X-Device-ID: <device-uuid>
Content-Type: application/json

{
  "moisture": 42.5,
  "temperature": null,
  "humidity": null,
  "irrigation_pump": false,
  "drain_pump": false,
  "sump_water": true
}
```

Success response `201`:

```json
{
  "id": 123,
  "moisture": 42.5,
  "recorded_at": "2026-12-03T10:10:50Z",
  "irrigation_pump": false,
  "drain_pump": false,
  "sump_water": true
}
```

Get readings:

```http
GET /api/sensors/readings/?device_id=<uuid>
```

The actual response field names are:

```json
[
  {
    "id": 123,
    "moisturereading": 42.5,
    "updatetime": "2026-12-03T10:10:50Z",
    "temperature": 24.1,
    "humidity": 63.0,
    "irrigation_pump": false,
    "drain_pump": false,
    "sump_water": true,
    "device_id": "<uuid>"
  }
]
```

Analytics:

```http
GET /api/sensors/analytics/?hours=24&device_id=<uuid>
```
