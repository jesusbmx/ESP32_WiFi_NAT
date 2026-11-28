
/*
 * WifiManager.h
 * Funciones para administrar WiFi (STA/AP) y NAT.
 */

#pragma once

#include <Arduino.h>

// Resultados posibles al solicitar una conexión WiFi.
enum class ConnectResult {
  Started,          // Credenciales guardadas y conexión iniciada.
  EmptySsid,        // El nombre de la red está vacío.
  InvalidPassword,  // Debe estar vacía (red abierta) o medir entre 8 y 63 caracteres.
  SaveFailed        // No se pudieron guardar las credenciales.
};

// Devuelve true si el ESP32 está conectado al router principal.
bool isStationConnected();

// Devuelve true si NAT se habilitó correctamente.
bool isNatEnabled();

// Desconecta el router y elimina las credenciales almacenadas.
void disconnectWiFi();

// Guarda las credenciales e inicia la conexión al router. La conexión
// continúa en segundo plano: el resultado se consulta con isStationConnected().
ConnectResult connectToWiFi(const String& ssid, const String& password);

// Configura e inicia el Access Point y la conexión al router principal. Debe llamarse desde setup().
void initWifiManager();

// Supervisa periódicamente el estado de la red WiFi. Debe llamarse desde loop().
void monitorWifi();
