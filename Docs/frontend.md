# Frontend Dashboard

The dashboard is React 18 loaded through an ESM import map and served by nginx.

## API origin

`frontend/index.html` sets `window.IOT_API_BASE`. Local hosts served on port `8080` target the API on port `8000`; other hosts use the hosted API default. Set `window.IOT_API_BASE` before the app module loads to override it.

## Request flow

```mermaid
sequenceDiagram
    participant UI
    participant API

    UI->>API: GET /api/
    API-->>UI: Endpoint index
    UI->>API: GET /api/auth/csrf/
    API-->>UI: CSRF token
    UI->>UI: Cache token for unsafe requests
    UI->>API: POST login, signup, refresh, or logout + X-CSRFToken
    API-->>UI: Access JWT + refresh cookie
    UI->>API: GET readings and analytics
    API-->>UI: JSON data
    UI->>UI: Render chart and metrics
```

## Features

- Login and signup dialog.
- Device registration.
- Moisture chart.
- Latest irrigation-pump, drain-pump, and sump-water status.
- Analytics summaries.
- Device credential display and copy.
- Polling for new readings.
- Automatic CSRF token acquisition and header attachment for unsafe API requests.

## nginx behavior

- Static assets are served under `/src/`.
- `/api/` is proxied to `backend:8000` in Docker Compose.
- `/health/` returns `ok`.
- Unknown app paths fall back to `index.html`.