# Security and Known Blockers

## Production checklist

1. Generate a strong `SECRET_KEY`.
2. Set `DEBUG=false`.
3. Set exact allowed hosts, CORS origins, and CSRF origins.
4. Use HTTPS for dashboard and API traffic.
5. Keep Wi-Fi credentials and device tokens out of Git.
6. Rotate credentials if they are exposed.
7. Restrict sensitive readings and analytics endpoints.
8. Add rate limiting and monitoring before public deployment.

## Known repository blockers

- `sensor/moistureSensor/credentials.h` contains real-looking credentials. Rotate those values and replace them with private placeholders or generated secrets.
- `frontend/src/static/index.js` contains unresolved merge-marker text. Resolve the conflict and serve a clean file.
- The ESP32 firmware constructs the server URL using the ESP32 IP; it must use the API host.
- Several firmware relay expressions and array indices need compile verification.
- The firmware includes actuator fields that are not stored by the current sensor model.
- Reading and analytics endpoints are public.
- Device tokens are stored in plaintext.

## Credential handling

Keep private files out of source control:

```gitignore
.env
.env.*
credentials.h
```

If a credential was committed:

```powershell
git rm --cached .env
git rm --cached sensor/moistureSensor/credentials.h
git commit -m "Remove exposed credentials"
git push
```

Git removal is not credential revocation. Rotate the exposed secret separately.
