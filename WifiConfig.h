/*
 * WifiConfig.h
 * Almacenamiento persistente de credenciales WiFi mediante NVS.
 */
#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "Config.h"

namespace WifiConfig {
  inline Preferences preferences;

  constexpr char NAMESPACE[] = "wifi-config";
  constexpr char SSID_KEY[] = "ssid";
  constexpr char PASSWORD_KEY[] = "password";

  inline bool loadCredentials(String& ssid, String& password) {
    preferences.begin(NAMESPACE, true);

    ssid = preferences.getString(SSID_KEY, "");
    password = preferences.getString(PASSWORD_KEY, "");

    preferences.end();

    return !ssid.isEmpty();
  }

  inline bool saveCredentials(const String& ssid, const String& password) {
    preferences.begin(NAMESPACE, false);

    const bool saved =
      preferences.putString(SSID_KEY, ssid) > 0 &&
      preferences.putString(PASSWORD_KEY, password) > 0;

    preferences.end();

    return saved;
  }

  inline void clearCredentials() {
    preferences.begin(NAMESPACE, false);

    preferences.remove(SSID_KEY);
    preferences.remove(PASSWORD_KEY);

    preferences.end();
  }

  // Una red abierta no usa contraseña; si la tiene, debe tener una longitud válida.
  inline bool isValidPassword(const String& password) {
    return password.isEmpty() ||
            (password.length() >= WIFI_PASSWORD_MIN_LENGTH &&
            password.length() <= WIFI_PASSWORD_MAX_LENGTH);
  }

}