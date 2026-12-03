# IoT — Apex Sensor Studio
Apex sensor studio is a group iot project aimed at illustration of iot in agriculture.
Thus constitutes to a sensor platform made up of ESP32 devices → Django API → React dashboard.

## Stack

| Layer | Tech |
|-------|------|
| Firmware | ESP32 / Arduino (`sensor/moistureSensor`) |
| Backend | Django 5 + DRF + SimpleJWT + **SQLite** (`api/`) |
| Frontend | React 18 (ESM importmap) + custom SVG chart |
| Ops | Docker Compose, GitHub Actions CI |

## Features

- **User auth** — signup / login / refresh / logout (JWT access + httpOnly refresh cookie, CSRF)
- **Device registration** — create a device, receive one-time `device_id` + `token`
- **Sensor ingest** — ESP32 posts `{"moisture": N}` with `Authorization: Bearer <token>` + `X-Device-ID`
- **Dashboard** — live moisture chart + analytics summary (`/api/sensors/analytics/`)
- **SQLite** — zero-config DB (persisted in Docker volume)
- **Docker** — production-ready images + Compose healthchecks
- **CI** — Django checks/tests + backend and frontend Docker image builds on `master` / `main`

## Quick start (local, no Docker)

```bash
cd api #navigate to the api folder in the terminal
Windows CMD: Run command ipconfig to get wireless connection ip address
Linux Terminal: Run command nslookup to get wifi ip address
python -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt
export SECRET_KEY=dev DEBUG=true
python manage.py migrate
python manage.py runserver 0.0.0.0:8000
```

Second terminal:

```bash
python -m http.server 8080 --bind 0.0.0.0 --directory frontend
```

Open `http://Wifi ip:8080`.

## Docker (local)

```bash
cp .env.example .env   # optional for local; required for prod values
docker compose up --build
# Frontend → http://Wifi ip:8080
# API      → http://Wifi ip:8000
# Health   → http://Wifi ip:8000/health/
```

SQLite lives in volume `apex_sensor_sqlite` (`/data/db.sqlite3`).

## Docker (production-style host)

```bash
cp .env.example .env
# Edit .env: SECRET_KEY, ALLOWED_HOSTS, FRONTEND_URL, CORS_*, CSRF_*

docker compose -f docker-compose.yml -f docker-compose.prod.yml up -d --build
```

Notes:
- For local development always consider running all services on the same wifi ip as the host server
- `DEBUG=false` refuses to start without a real `SECRET_KEY`
- Frontend nginx proxies `/api/` to `backend` in Compose and serves `/health/` locally
- Gunicorn workers: set `WEB_CONCURRENCY` (default 2 local / 3 prod overlay)
- Behind TLS (Render, Caddy, nginx): `X-Forwarded-Proto` is trusted for secure cookies.
- All the available files are still under development thus are still continuously updated

### Render (API service)

| Setting | Value |
|---------|--------|
| Root Directory | repository root |
| Dockerfile Path | `api/Dockerfile` |
| Health Check Path | `/health/` |
| `ALLOWED_HOSTS` | `firmwarebackend.onrender.com` |
| `FRONTEND_URL` | `https://apex-sensor-lab.onrender.com` |
| `CORS_ALLOWED_ORIGINS` | `https://apex-sensor-lab.onrender.com` | still under development
| `CSRF_TRUSTED_ORIGINS` | `https://apex-sensor-lab.onrender.com` |
| Other required env | `SECRET_KEY`, `DEBUG=false` |

Persistent disk (optional): mount at `/data` and set `SQLITE_PATH=/data/db.sqlite3`.

### Render (frontend service)

Create a separate Docker Web Service for the dashboard:

| Setting | Value |
|---------|--------|
| Root Directory | repository root |
| Dockerfile Path | `frontend/Dockerfile` |
| Health Check Path | `/health/` |

The frontend uses `https://firmwarebackend.onrender.com` as its production API origin. Set the API service's CORS and CSRF trusted origins to the frontend service's exact `https://...onrender.com` URL.

## API map

| Method | Path | Auth | Purpose |
|--------|------|------|---------|
| GET | `/` | — | Landing page |
| GET | `/api/` | — | Discover endpoints |
| GET | `/health/` | — | Health check |
| GET | `/api/health/` | — | Health check (alias) |
| GET | `/api/auth/csrf/` | — | CSRF cookie + token |
| POST | `/api/auth/signup/` | — | Create account |
| POST | `/api/auth/login/` | — | Login |
| POST | `/api/auth/refresh/` | cookie | New access token |
| POST | `/api/auth/logout/` | JWT | Blacklist refresh |
| POST | `/api/devices/` | JWT | Register device |
| GET | `/api/sensors/readings/` | — | Time-series |
| POST | `/api/sensors/readings/` | Device token | Ingest reading |
| GET | `/api/sensors/analytics/` | — | Aggregates |

## ESP32 credentials

After registering a device in the UI, add values into `sensor/moistureSensor/credentials.h`:

```cpp
namespace credentials {
  const char wifi[] = "...";
  const char wifiPassword[] = "...";
  const char server_url[] = "http://<API-host>:8000/api/sensors/readings/";
  const char device_id[] = "<uuid>";
  const char device_token[] = "<token>";
}
```

For local HTTP testing, use the API server's LAN IP since `localhost` on the ESP32 refers to the device itself. HTTPS requires defining `API_SERVER_ROOT_CA` in the private `credentials.h`; the firmware refuses HTTPS when no root CA is configured.

## Tests

```bash
cd api
export SECRET_KEY=dev DEBUG=true
pytest -q
```
## Contributors

| Name | RegNo | Account|
|----------------|-------|--------|
| Musika Hillary | AIU/W/A25/BIT/2913| `hillarymusika-cell`| 
| Kakuru Kenneth | - | - |
| Abigaba Prossy | - | - |
| Akankwasa Jonath| - | - |
| Wandera Aron Jordan | - | - |
| Kalondozi Douglus | - | - |
| Namukwaya Benna | - | - |

#### Author note
```json
{
  "note":"Apex sensor studio is a year 2 semster 2 end of semster assesment project. It has been documented to be in line with software engineering practices.",
  "author":"This project is open for collaboration, and therefore viewers are encouraged to raise issues and also make requests for changes",
  "team":"This project can be downloaded `$ CMD git clone https://git@github.com/hillarymusika-cell/iot.git` and used for education purposes, reference and also training other industrial Internet of things devices",
  "encouragement":"System design/ software development is not a one time task, it involves series of event that require decision making. Always start with fundamentals then build real projects. Do not waste time learning many programming languages because all perform the same task. Feel free and use any AI tool of your wish for learning and debugging but always never skip programming basics since we programmers/Developerds are accountable for the code we write in production",
  "reminder":"AI is a tool for those who know what to use it for",
  "security":"Keep all credentials in a .env file, if uploaded then use `${git rm -f cached fileName}` then add the file to .gitignore after stage and commit changes",
  "legal":" Repository authors shall not be accountable for misuse of code from this repository and therefore users are encouraged to take ethical actions while using this project as their reference",
  "future":" More updates are to be made so as to support admin supperuser , Iot api generation and also meet the deployment stundard of multiprogramming && distributed systems"
  "final remark":"Thanks for visiting our site" 
}
```
