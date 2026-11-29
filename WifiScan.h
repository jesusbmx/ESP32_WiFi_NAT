#pragma once

/*
 * WifiScan.cpp
 * Implementación del escaneo de redes WiFi.
 *
 * Gestiona el escaneo asíncrono, los resultados
 * encontrados y el estado actual del escaneo.
 */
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


namespace WifiScan {

  // Estado actual del escaneo.
  inline WifiScanStatus scanStatus = WifiScanStatus::IDLE;

  // Cantidad de redes encontradas.
  inline int networkCount = 0;

  // ---------------------------------------------------------------------
  // Escaneo WiFi
  // ---------------------------------------------------------------------

  // Inicia un nuevo escaneo asíncrono.
  inline bool startScan() {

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
  inline WifiScanStatus getStatus() {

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
  inline int getNetworkCount() {

    if (getStatus() != WifiScanStatus::COMPLETE) {
      return 0;
    }

    return networkCount;
  }

  // Obtiene la información de una red por su índice.
  inline bool getNetwork(int index, WifiScanNetwork& network) {

    if (getStatus() != WifiScanStatus::COMPLETE) {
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
  inline void clearWifiScanResults() {

    WiFi.scanDelete();

    networkCount = 0;
    scanStatus = WifiScanStatus::IDLE;
  }
}