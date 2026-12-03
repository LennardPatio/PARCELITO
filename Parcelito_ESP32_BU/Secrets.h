#pragma once

static const char* WIFI_SSID = "FIBERPATIO_2NDFLOOR";
static const char* WIFI_PASSWORD = "FIBERPATIO0801";

// replace "YOUR_PC_IP" with the current IPv4 address of the PC running Flask.
static const char* SERVER_URL =
  "http://YOUR_PC_IP:8080/api/device/report";

static const char* COMMAND_URL =
  "http://YOUR_PC_IP:8080/api/device/next-command";

// must exactly match PARCELITO_DEVICE_KEY set in the Flask terminal.
static const char* DEVICE_KEY = "PARCELITO-DEV-KEY-SAMPLE";
