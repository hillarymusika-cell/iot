# Apex Sensor Studio Documentation

Apex Sensor Studio is an end-to-end IoT project for measuring soil moisture with an ESP32, storing readings in a Django API, and displaying results in a browser dashboard.

## Documentation map

- [System architecture](architecture.md)
- [Data flows](data-flows.md)
- [API reference](api.md)
- [Backend and configuration](backend.md)
- [ESP32 firmware](sensor.md)
- [User authentication](userauth.md)
- [Device authentication](deviceauth.md)
- [Frontend dashboard](frontend.md)
- [Deployment guide](deployment.md)
- [Security and known blockers](security.md)

## Components

| Component | Location | Responsibility |
|---|---|---|
| ESP32 firmware | `sensor/moistureSensor/` | Read the moisture sensor, control pumps and drainage, and submit telemetry |
| Django REST API | `api/` | Authenticate users and devices, store readings, and calculate analytics |
| SQLite database | Docker volume or `api/db.sqlite3` | Persist users, devices, readings, and JWT blacklist records |
| React dashboard | `frontend/` | Sign users in, register devices, and visualize readings |
| Docker Compose | `docker-compose*.yml` | Run the API and dashboard locally or in a production-style environment |

## Quick start

### Docker Compose

```powershell
Copy-Item .env.example .env
docker compose up --build
```

Open:

- Dashboard: `http://localhost:8080`
- API: `http://localhost:8000`
- Health: `http://localhost:8000/health/`

### Django only

```powershell
cd api
python -m venv .venv
.venv\Scripts\Activate.ps1
pip install -r requirements.txt
$env:SECRET_KEY = "dev-insecure-key"
$env:DEBUG = "true"
python manage.py migrate
python manage.py runserver 0.0.0.0:8000
```

Serve the dashboard separately with a static HTTP server or use Docker Compose.

