
/*
 * WifiManager.h
 * Administración de conectividad WiFi.
 *
 * Gestiona el Access Point, la conexión al router,
 * los eventos WiFi y la supervisión de red.
 */

#pragma once

#include <Arduino.h>
#include <WiFi.h>

// Resultados posibles al solicitar una conexión WiFi.
enum class WifiConnectResult {
  Started,
  EmptySsid,
  InvalidPassword,
  SaveFailed
};

// ---------------------------------------------------------------------
// Conectividad WiFi
// ---------------------------------------------------------------------

// Inicializa el Access Point y la conexión STA.
void initWifiManager();

// Supervisa periódicamente el estado de WiFi y NAT.
void monitorWifi();

// Devuelve true si el ESP32 está conectado al router.
bool isStationConnected();

// Guarda las credenciales e inicia la conexión.
WifiConnectResult connectToWiFi(
  const String& ssid,
  const String& password
);

// Desconecta el router y elimina las credenciales.
void disconnectWiFi();
