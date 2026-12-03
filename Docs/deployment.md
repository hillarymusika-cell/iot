# Deployment

## Environment

Copy `.env.example` to `.env`, then set:

- `SECRET_KEY`: long, random, private value.
- `DEBUG=false` for production.
- `ALLOWED_HOSTS`: exact public API host names.
- `FRONTEND_URL`: exact dashboard origin.
- `CORS_ALLOWED_ORIGINS`: exact dashboard origin.
- `CSRF_TRUSTED_ORIGINS`: exact dashboard origin.

`FRONTEND_URL` may be provided with or without a scheme. Scheme-less values use HTTP when `DEBUG=true` and HTTPS otherwise.

## Docker Compose

Local deployment:

```powershell
docker compose up --build
```

Production-style overlay:

```powershell
docker compose -f docker-compose.yml -f docker-compose.prod.yml up -d --build
```

## Persistence

The backend writes to `/data/db.sqlite3` in the named volume `apex_sensor_sqlite`. Back up the volume or database before destructive operations.

## Health checks

- Backend: `GET /health/`
- Frontend: `GET /health/`

The backend entrypoint applies migrations and collects static files before starting Gunicorn.

## TLS and reverse proxies

Set `X-Forwarded-Proto: https` at a TLS terminator. Django trusts this header for proxy SSL detection and secure cookie behavior.

Only enable HSTS with `ENABLE_HSTS=true` after confirming HTTPS is permanent for every served hostname.

## Split-host deployment

For separate frontend and backend hosts:

```text
FRONTEND_URL=https://<frontend-host>
CORS_ALLOWED_ORIGINS=https://<frontend-host>
CSRF_TRUSTED_ORIGINS=https://<frontend-host>
```

Set the browser API origin before loading `frontend/src/static/index.js`, using `window.IOT_API_BASE` or `frontend/index.html`.
