from datetime import timedelta
from unittest.mock import patch

import pytest
from django.conf import settings
from django.contrib.auth import get_user_model
from django.utils import timezone
from rest_framework.test import APIClient

from apps.devices.models import Device
from apps.sensors.models import SensorReading
from config.settings import _normalize_frontend_url, get_wifi_ip

User = get_user_model()


@pytest.mark.parametrize(
    ("value", "debug", "expected"),
    [
        ("192.168.100.63:8080", True, "http://192.168.100.63:8080"),
        ("192.168.100.63:8080", False, "http://192.168.100.63:8080"),
        ("localhost:8080", False, "http://localhost:8080"),
        ("dashboard.example.com", False, "https://dashboard.example.com"),
        ("https://dashboard.example.com/", True, "https://dashboard.example.com"),
    ],
)
def test_frontend_url_is_absolute(value, debug, expected):
    assert _normalize_frontend_url(value, debug=debug) == expected


@pytest.mark.parametrize(
    "origin",
    ["http://127.0.0.1:8080", settings.FRONTEND_URL],
)
def test_frontend_origins_are_allowed_for_cors(api, origin):
    response = api.get("/api/", HTTP_ORIGIN=origin)

    assert response.status_code == 200
    assert response["Access-Control-Allow-Origin"] == origin


def test_get_wifi_ip_returns_none_when_network_is_unavailable():
    with patch("config.settings.socket.socket") as socket_factory:
        socket_factory.return_value.__enter__.return_value.connect.side_effect = OSError

        assert get_wifi_ip() is None


@pytest.fixture
def api():
    return APIClient()


@pytest.fixture
def user(db):
    return User.objects.create_user(username="alice", email="alice@example.com", password="Secret123!")


@pytest.mark.django_db
def test_home_and_api_index(api):
    r = api.get("/")
    assert r.status_code == 200
    assert r["Content-Type"].startswith("text/html")
    assert b"Apex Sensor Studio" in r.content
    assert f'href="{settings.FRONTEND_URL}/?auth=signup"'.encode() in r.content
    assert f'href="{settings.FRONTEND_URL}/?view=analytics"'.encode() in r.content
    assert b'href="/api/' not in r.content

    r = api.get("/health/")
    assert r.status_code == 200
    assert r.json() == {"status": 200}

    r = api.get("/api/")
    assert r.status_code == 200
    assert r.json() == {
        "auth": {
            "csrf": "/api/auth/csrf/",
            "signup": "/api/auth/signup/",
            "login": "/api/auth/login/",
            "refresh": "/api/auth/refresh/",
            "logout": "/api/auth/logout/",
        },
        "devices": "/api/devices/",
        "readings": "/api/sensors/readings/",
        "analytics": "/api/sensors/analytics/",
    }


@pytest.mark.django_db
def test_signup_login_refresh_flow(api):
    r = api.get("/api/auth/csrf/")
    assert r.status_code == 200
    assert "csrfToken" in r.json()

    r = api.post(
        "/api/auth/signup/",
        {"email": "bob@example.com", "password": "Secret123!", "confirm_password": "Secret123!"},
        format="json",
    )
    assert r.status_code == 201
    body = r.json()
    assert "access" in body
    assert body["user"]["email"] == "bob@example.com"

    r = api.post(
        "/api/auth/login/",
        {"email": "bob@example.com", "password": "Secret123!"},
        format="json",
    )
    assert r.status_code == 200
    assert "access" in r.json()


@pytest.mark.django_db
def test_device_registration_and_ingest(api, user):
    api.force_authenticate(user=user)
    r = api.post("/api/devices/", {"name": "Greenhouse"}, format="json")
    assert r.status_code == 201
    data = r.json()
    device_id = data["device_id"]
    token = data["token"]

    client = APIClient()
    client.credentials(HTTP_AUTHORIZATION=f"Bearer {token}", HTTP_X_DEVICE_ID=device_id)
    r = client.post(
        "/api/sensors/readings/",
        {
            "moisture": 42.5,
            "irrigation_pump": True,
            "drain_pump": False,
            "sump_water": True,
        },
        format="json",
    )
    assert r.status_code == 201
    assert SensorReading.objects.count() == 1
    reading = SensorReading.objects.get()
    assert reading.irrigation_pump is True
    assert reading.drain_pump is False
    assert reading.sump_water is True
    assert r.json()["irrigation_pump"] is True

    r = api.get("/api/sensors/readings/")
    assert r.status_code == 200
    rows = r.json()
    assert len(rows) == 1
    assert rows[0]["moisturereading"] == 42.5
    assert rows[0]["irrigation_pump"] is True
    assert rows[0]["drain_pump"] is False
    assert rows[0]["sump_water"] is True


@pytest.mark.django_db
def test_sensor_ingest_keeps_optional_fields_optional(api, user):
    device = Device.objects.create(owner=user, name="Legacy sensor")
    client = APIClient()
    client.credentials(
        HTTP_AUTHORIZATION=f"Bearer {device.token}",
        HTTP_X_DEVICE_ID=str(device.id),
    )

    response = client.post(
        "/api/sensors/readings/",
        {"moisture": 42.5},
        format="json",
    )

    assert response.status_code == 201
    reading = SensorReading.objects.get()
    assert reading.irrigation_pump is None
    assert reading.drain_pump is None
    assert reading.sump_water is None


@pytest.mark.django_db
def test_readings_feed_returns_latest_500_in_chronological_order(api, user):
    device = Device.objects.create(owner=user, name="Long-running sensor")
    readings = [
        SensorReading(device=device, moisture=float(index))
        for index in range(501)
    ]
    SensorReading.objects.bulk_create(readings)

    start = timezone.now()
    for index, reading in enumerate(readings):
        reading.recorded_at = start + timedelta(seconds=index)
    SensorReading.objects.bulk_update(readings, ["recorded_at"])

    response = api.get("/api/sensors/readings/")

    assert response.status_code == 200
    rows = response.json()
    assert len(rows) == 500
    assert rows[0]["moisturereading"] == 1
    assert rows[-1]["moisturereading"] == 500


@pytest.mark.django_db
def test_analytics_summary(api, user):
    device = Device.objects.create(owner=user, name="Plot A")
    SensorReading.objects.create(device=device, moisture=30.0)
    SensorReading.objects.create(device=device, moisture=50.0)

    r = api.get("/api/sensors/analytics/")
    assert r.status_code == 200
    body = r.json()
    assert body["sample_count"] == 2
    assert body["moisture"]["avg"] == 40.0
    assert body["moisture"]["min"] == 30.0
    assert body["moisture"]["max"] == 50.0
