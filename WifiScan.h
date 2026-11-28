
/*
 * WifiScan.h
 * Administración del escaneo de redes WiFi.
 *
 * Permite realizar escaneos asíncronos y consultar
 * la información de las redes encontradas.
 */

#pragma once

#include <Arduino.h>
#include <WiFi.h>

// Estados posibles del escaneo WiFi.
enum class WifiScanStatus {
  IDLE,       // No hay ningún escaneo iniciado.
  RUNNING,    // El escaneo sigue en ejecución.
  COMPLETE,   // El escaneo terminó correctamente.
  FAILED      // El escaneo falló.
};

// Información de una red WiFi encontrada.
struct WifiScanNetwork {
  String ssid;                    // Nombre de la red.
  int32_t rssi;                   // Intensidad de señal.
  uint8_t channel;                // Canal WiFi.
  wifi_auth_mode_t encryption;    // Tipo de seguridad.
};

// ---------------------------------------------------------------------
// Escaneo WiFi
// ---------------------------------------------------------------------

// Inicia un nuevo escaneo asíncrono.
bool startWifiScan();

// Consulta el estado actual del escaneo.
WifiScanStatus getWifiScanStatus();

// Devuelve la cantidad de redes encontradas.
int getWifiScanNetworkCount();

// Obtiene la información de una red por su índice.
bool getWifiScanNetwork(int index, WifiScanNetwork& network);

// Elimina los resultados del último escaneo.
void clearWifiScanResults();
