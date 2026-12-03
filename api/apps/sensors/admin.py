from django.contrib import admin

from .models import SensorReading


@admin.register(SensorReading)
class SensorReadingAdmin(admin.ModelAdmin):
    list_display = (
        "device",
        "moisture",
        "temperature",
        "humidity",
        "irrigation_pump",
        "drain_pump",
        "sump_water",
        "recorded_at",
    )
    list_filter = ("device",)
    ordering = ("-recorded_at",)
