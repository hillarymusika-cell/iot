# User Authentication

```mermaid
sequenceDiagram
    participant Browser
    participant API
    participant DB

    Browser->>API: GET /api/auth/csrf/
    API-->>Browser: csrfToken + CSRF cookie
    Browser->>API: POST signup or login
    API->>DB: Validate or create user
    DB-->>API: User record
    API-->>Browser: Access token + HttpOnly refresh cookie
```

## Signup

- Email is normalized to lowercase.
- Email must be unique.
- Password must be at least 8 characters.
- Confirmation password must match.
- Django password validators are applied.
- Django creates a generated username from the email local part.

## Login

Login accepts email and password. Email lookup is case-insensitive. Invalid credentials return `401 Invalid email or password`.

## Refresh

The refresh endpoint reads `refresh_token` from the HttpOnly cookie or request body.

The frontend requests a CSRF token automatically before its first unsafe API request, caches it for the page session, and attaches it as `X-CSRFToken` to login, signup, refresh, and logout requests.

## Logout

Logout requires a valid access token. It blacklists the refresh token when present and removes the refresh cookie.