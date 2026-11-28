
/*
 * WifiScan.cpp
 * Implementación del escaneo de redes WiFi.
 *
 * Gestiona el escaneo asíncrono, los resultados
 * encontrados y el estado actual del escaneo.
 */

#include "WifiScan.h"

namespace {

  // Estado actual del escaneo.
  WifiScanStatus scanStatus = WifiScanStatus::IDLE;

  // Cantidad de redes encontradas.
  int networkCount = 0;

}

// ---------------------------------------------------------------------
// Escaneo WiFi
// ---------------------------------------------------------------------

// Inicia un nuevo escaneo asíncrono.
bool startWifiScan() {

  // Evita iniciar otro escaneo mientras uno está en ejecución.
  if (WiFi.scanComplete() == WIFI_SCAN_RUNNING) {
    scanStatus = WifiScanStatus::RUNNING;
    return false;
  }

  // Elimina los resultados anteriores.
  WiFi.scanDelete();

  networkCount = 0;

  // Inicia el escaneo sin bloquear el programa.
  const int result = WiFi.scanNetworks(true, false);

  if (result == WIFI_SCAN_RUNNING) {
    scanStatus = WifiScanStatus::RUNNING;
    return true;
  }

  scanStatus = WifiScanStatus::FAILED;
  return false;
}

// Consulta el estado actual del escaneo.
WifiScanStatus getWifiScanStatus() {

  // No consulta WiFi.scanComplete() si todavía no se ha iniciado
  // ningún escaneo desde este módulo.
  if (scanStatus == WifiScanStatus::IDLE) {
    return scanStatus;
  }

  const int result = WiFi.scanComplete();

  if (result == WIFI_SCAN_RUNNING) {
    scanStatus = WifiScanStatus::RUNNING;
  }
  else if (result == WIFI_SCAN_FAILED) {
    scanStatus = WifiScanStatus::FAILED;
  }
  else {
    networkCount = result;
    scanStatus = WifiScanStatus::COMPLETE;
  }

  return scanStatus;
}

// Devuelve la cantidad de redes encontradas.
int getWifiScanNetworkCount() {

  if (getWifiScanStatus() != WifiScanStatus::COMPLETE) {
    return 0;
  }

  return networkCount;
}

// Obtiene la información de una red por su índice.
bool getWifiScanNetwork(int index, WifiScanNetwork& network) {

  if (getWifiScanStatus() != WifiScanStatus::COMPLETE) {
    return false;
  }

  if (index < 0 || index >= networkCount) {
    return false;
  }

  network.ssid = WiFi.SSID(index);
  network.rssi = WiFi.RSSI(index);
  network.channel = WiFi.channel(index);
  network.encryption = WiFi.encryptionType(index);

  return true;
}

// Elimina los resultados del último escaneo.
void clearWifiScanResults() {

  WiFi.scanDelete();

  networkCount = 0;
  scanStatus = WifiScanStatus::IDLE;
}
