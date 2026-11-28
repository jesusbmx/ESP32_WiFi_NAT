/*
 * WifiConfig.h
 * Administración del almacenamiento de credenciales WiFi.
 */

#pragma once

#include <Arduino.h>

bool loadWiFiCredentials(String& ssid, String& password);
bool saveWiFiCredentials(const String& ssid, const String& password);
void clearWiFiCredentials();
bool isValidPassword(const String& password);