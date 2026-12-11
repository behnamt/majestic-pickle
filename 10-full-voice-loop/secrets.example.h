// Copy this file to secrets.h in the same folder and fill it in.
// secrets.h is git-ignored, so your password and key stay off GitHub.
#pragma once

// 2.4 GHz network only: the ESP32-S3 has no 5 GHz radio.
#define WIFI_SSID      "your-network"
#define WIFI_PASSWORD  "your-password"

// Create a key at https://aistudio.google.com/apikey
#define GEMINI_API_KEY "your-api-key"

// A Live model your key can use (see the model list in AI Studio).
// Not a secret, but it is a setting: change it here, or at run time with /model.
#define GEMINI_MODEL   "gemini-4-live"
