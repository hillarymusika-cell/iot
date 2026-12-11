import os
from datetime import timedelta
from pathlib import Path
import socket
import ipaddress
from dotenv import load_dotenv

load_dotenv()


def get_wifi_ip() -> str | None:
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
            sock.settimeout(1)
            sock.connect(("8.8.8.8", 80))
            return sock.getsockname()[0]
    except OSError:
        return None


def get_lan_ips() -> list[str]:
    ips: set[str] = set()
    wifi_ip = get_wifi_ip()
    if wifi_ip:
        ips.add(wifi_ip)

    try:
        for address in socket.getaddrinfo(socket.gethostname(), None):
            ips.add(address[4][0])
    except OSError:
        pass

    lan_ips: list[str] = []
    for value in ips:
        try:
            address = ipaddress.ip_address(value)
        except ValueError:
            continue
        if address.is_private or address.is_loopback:
            lan_ips.append(str(address))
    return sorted(set(lan_ips))


BASE_DIR = Path(__file__).resolve().parent.parent

SECRET_KEY = os.getenv("SECRET_KEY")
DEBUG = os.getenv("DEBUG", "true").lower() in ("1", "true", "yes")
_WIFI_IP = get_wifi_ip()
_LAN_IPS = get_lan_ips()
_DEFAULT_ALLOWED_HOSTS = ["localhost", "127.0.0.1", *_LAN_IPS]
if os.getenv("RENDER_EXTERNAL_HOSTNAME"):
    _DEFAULT_ALLOWED_HOSTS.append(os.getenv("RENDER_EXTERNAL_HOSTNAME"))

ALLOWED_HOSTS = [
    h.strip()
    for h in os.getenv("ALLOWED_HOSTS", ",".join(_DEFAULT_ALLOWED_HOSTS)).split(",")
    if h.strip()
]
for _host in _DEFAULT_ALLOWED_HOSTS:
    if _host not in ALLOWED_HOSTS:
        ALLOWED_HOSTS.append(_host)

INSTALLED_APPS = [
    "django.contrib.admin",
    "django.contrib.auth",
    "django.contrib.contenttypes",
    "django.contrib.sessions",
    "django.contrib.messages",
    "django.contrib.staticfiles",
    "corsheaders",
    "rest_framework",
    "rest_framework_simplejwt.token_blacklist",
    "apps.accounts",
    "apps.devices",
    "apps.sensors",
]

MIDDLEWARE = [
    "django.middleware.security.SecurityMiddleware",
    "whitenoise.middleware.WhiteNoiseMiddleware",
    "corsheaders.middleware.CorsMiddleware",
    "django.contrib.sessions.middleware.SessionMiddleware",
    "django.middleware.common.CommonMiddleware",
    "django.middleware.csrf.CsrfViewMiddleware",
    "django.contrib.auth.middleware.AuthenticationMiddleware",
    "django.contrib.messages.middleware.MessageMiddleware",
    "django.middleware.clickjacking.XFrameOptionsMiddleware",
]

ROOT_URLCONF = "config.urls"

TEMPLATES = [
    {
        "BACKEND": "django.template.backends.django.DjangoTemplates",
        "DIRS": [BASE_DIR / "templates"],
        "APP_DIRS": True,
        "OPTIONS": {
            "context_processors": [
                "django.template.context_processors.debug",
                "django.template.context_processors.request",
                "django.contrib.auth.context_processors.auth",
                "django.contrib.messages.context_processors.messages",
            ],
        },
    },
]

WSGI_APPLICATION = "config.wsgi.application"

# SQLite — appropriate for small projects / single-node deployments
DATABASES = {
    "default": {
        "ENGINE": "django.db.backends.sqlite3",
        "NAME": os.getenv("SQLITE_PATH", str(BASE_DIR / "db.sqlite3")),
        "OPTIONS": {
            # Safer concurrent reads when multiple gunicorn workers share one file
            "timeout": 20,
        },
    }
}

AUTH_PASSWORD_VALIDATORS = [
    {"NAME": "django.contrib.auth.password_validation.UserAttributeSimilarityValidator"},
    {"NAME": "django.contrib.auth.password_validation.MinimumLengthValidator"},
    {"NAME": "django.contrib.auth.password_validation.CommonPasswordValidator"},
    {"NAME": "django.contrib.auth.password_validation.NumericPasswordValidator"},
]

LANGUAGE_CODE = "en-us"
TIME_ZONE = "UTC"
USE_I18N = True
USE_TZ = True

STATIC_URL = "static/"
STATIC_ROOT = BASE_DIR / "staticfiles"
STORAGES = {
    "staticfiles": {
        "BACKEND": "whitenoise.storage.CompressedManifestStaticFilesStorage",
    },
}

DEFAULT_AUTO_FIELD = "django.db.models.BigAutoField"

def _normalize_frontend_url(value: str, *, debug: bool) -> str:
    value = value.strip()
    if "://" not in value:
        host = value.split("/", 1)[0].split(":", 1)[0]
        is_local_host = host in {"localhost", "127.0.0.1", "::1"}
        if not is_local_host:
            try:
                is_local_host = ipaddress.ip_address(host).is_private
            except ValueError:
                is_local_host = False
        scheme = "http" if debug or is_local_host else "https"
        value = f"{scheme}://{value.lstrip('/')}"
    return value.rstrip("/")


# Hosted dashboard (override with FRONTEND_URL env for local compose)
FRONTEND_URL = _normalize_frontend_url(
    os.getenv("FRONTEND_URL") or "https://apex-sensor-lab.onrender.com",
    debug=DEBUG,
)

_DEFAULT_CORS = (
    "http://localhost:3000,"
    "http://0.0.0.0:8080,"
    "http://127.0.0.1:3000,"
    "http://127.0.0.1:8080,"
    "http://localhost:5173,"
    "http://127.0.0.1:5173,"
    "http://127.0.0.1:4011,"
    "http://localhost:8080,"
    "https://apex-sensor-lab.onrender.com"
)
if FRONTEND_URL not in _DEFAULT_CORS.split(","):
    _DEFAULT_CORS += f",{FRONTEND_URL}"
for _lan_ip in _LAN_IPS:
    _DEFAULT_CORS += f",http://{_lan_ip}:8080,http://{_lan_ip}:80"

CORS_ALLOW_CREDENTIALS = True
CORS_ALLOWED_ORIGINS = [
    o.strip()
    for o in os.getenv("CORS_ALLOWED_ORIGINS", "".join(_DEFAULT_CORS)).split(",")
    if o.strip()
]
for _origin in _DEFAULT_CORS.split(","):
    if _origin and _origin not in CORS_ALLOWED_ORIGINS:
        CORS_ALLOWED_ORIGINS.append(_origin)

CORS_ALLOWED_ORIGIN_REGEXES = [
    r"^http://(?:10(?:\.\d{1,3}){3}|172\.(?:1[6-9]|2\d|3[0-1])(?:\.\d{1,3}){2}|192\.168(?:\.\d{1,3}){2})(?::\d+)?$",
]

CSRF_TRUSTED_ORIGINS = [
    o.strip()
    for o in os.getenv(
        "CSRF_TRUSTED_ORIGINS",
        os.getenv("CORS_ALLOWED_ORIGINS", "".join(_DEFAULT_CORS)),
    ).split(",")
    if o.strip()
]
for _origin in CORS_ALLOWED_ORIGINS:
    if _origin not in CSRF_TRUSTED_ORIGINS:
        CSRF_TRUSTED_ORIGINS.append(_origin)

# Trust TLS terminated by Render / nginx / load balancer
SECURE_PROXY_SSL_HEADER = ("HTTP_X_FORWARDED_PROTO", "https")
USE_X_FORWARDED_HOST = True

if not DEBUG:
    SECURE_CONTENT_TYPE_NOSNIFF = True
    SESSION_COOKIE_SECURE = True
    CSRF_COOKIE_SECURE = True
    # Only enable HSTS when you always serve HTTPS in production
    if os.getenv("ENABLE_HSTS", "false").lower() in ("1", "true", "yes"):
        SECURE_HSTS_SECONDS = int(os.getenv("SECURE_HSTS_SECONDS", "31536000"))
        SECURE_HSTS_INCLUDE_SUBDOMAINS = True

REST_FRAMEWORK = {
    "DEFAULT_AUTHENTICATION_CLASSES": (
        "rest_framework_simplejwt.authentication.JWTAuthentication",
        "rest_framework.authentication.SessionAuthentication",
    ),
    "DEFAULT_PERMISSION_CLASSES": ("rest_framework.permissions.IsAuthenticated",),
    "DEFAULT_PAGINATION_CLASS": "rest_framework.pagination.PageNumberPagination",
    "PAGE_SIZE": 100,
}

SIMPLE_JWT = {
    "ACCESS_TOKEN_LIFETIME": timedelta(hours=12),
    "REFRESH_TOKEN_LIFETIME": timedelta(days=7),
    "ROTATE_REFRESH_TOKENS": True,
    "BLACKLIST_AFTER_ROTATION": True,
    "AUTH_HEADER_TYPES": ("Bearer",),
}

JWT_AUTH_COOKIE = "refresh_token"
# Cross-site frontend needs SameSite=None + Secure when not DEBUG
JWT_AUTH_SECURE = not DEBUG
JWT_AUTH_HTTPONLY = True
JWT_AUTH_SAMESITE = "None" if not DEBUG else "Lax"

CSRF_COOKIE_SECURE = not DEBUG
CSRF_COOKIE_SAMESITE = "None" if not DEBUG else "Lax"
SESSION_COOKIE_SECURE = not DEBUG
SESSION_COOKIE_SAMESITE = "None" if not DEBUG else "Lax"
