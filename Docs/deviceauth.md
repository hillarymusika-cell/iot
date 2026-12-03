# Device Authentication

Each registered ESP32 device has:

- A UUID `device_id`.
- A random device `token`.
- An owner user.
- An active/inactive flag.

The device sends both credentials with telemetry:

```http
Authorization: Bearer <device-token>
X-Device-ID: <device-uuid>
```

The API verifies that the UUID and token identify the same active device.

## Registration

```http
POST /api/devices/
Authorization: Bearer <access-jwt>
Content-Type: application/json

{"name":"Greenhouse A"}
```

The response returns the UUID and plain token once:

```json
{
  "device_id":"<uuid>",
  "token":"<device-token>",
  "name":"Greenhouse A"
}
```

Treat the token as a secret and provision it through a private credentials file. The list endpoint does not return device tokens.