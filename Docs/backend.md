# Backend

The backend is Django 5.0.6 with Django REST Framework and SimpleJWT. SQLite is used for a small, single-node installation.

## Major files

- `api/config/settings.py`: environment, middleware, database, CORS, CSRF, JWT, and static configuration.
- `api/config/urls.py`: health, landing, API index, admin, and app routes.
- `api/apps/accounts/`: signup, login, refresh, and logout.
- `api/apps/devices/`: device model and authenticated device registration.
- `api/apps/sensors/`: device authentication, ingestion, listing, and analytics.
- `api/tests/test_auth_and_readings.py`: API integration tests.

## Environment variables

| Variable | Purpose |
|---|---|
| `SECRET_KEY` | Django cryptographic secret |
| `DEBUG` | Enables local behavior |
| `SQLITE_PATH` | SQLite file path |
| `ALLOWED_HOSTS` | Comma-separated host names, including the API hostname or LAN IP |
| `FRONTEND_URL` | Dashboard URL exposed by the landing page |
| `CORS_ALLOWED_ORIGINS` | Browser origins allowed to call the API |
| `CSRF_TRUSTED_ORIGINS` | Origins trusted for CSRF |
| `ENABLE_HSTS` | Opt-in HTTP Strict Transport Security |
| `WEB_CONCURRENCY` | Gunicorn worker count |
| `GUNICORN_TIMEOUT` | Gunicorn request timeout |

See `.env.example` for deployment values.

## JWT behavior

- Access lifetime: 12 hours.
- Refresh lifetime: 7 days.
- Refresh rotation: enabled.
- Refresh blacklist after rotation: enabled.
- Authorization type: `Bearer`.
- Refresh cookie: `refresh_token`.
- Cookie `SameSite` is `Lax` in debug mode and `None` in production.
- Secure cookies are enabled outside debug mode.

## Database startup

The container entrypoint:

1. Rejects missing production secrets.
2. Creates the configured SQLite directory.
3. Applies migrations.
4. Collects static files.
5. Starts Gunicorn.

## Tests

```powershell
cd api
$env:SECRET_KEY = "dev-test-key"
$env:DEBUG = "true"
pytest -q
```