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

#include "Config.h"
#include "WifiConfig.h"
#include "WifiNAT.h"

// Resultados posibles al solicitar una conexión WiFi.
enum class WifiConnectResult {
  Started,
  EmptySsid,
  InvalidPassword,
  SaveFailed
};

namespace WifiManager {

  // Control del intervalo de supervisión.
  inline unsigned long lastStatusCheck = 0;

  // ---------------------------------------------------------------------
  // Eventos WiFi
  // ---------------------------------------------------------------------

  // Imprime un separador seguido del título de un evento.
  inline void logEvent(const char* title) {
    Serial.println("--------------------------------");
    Serial.println(title);
  }

  // Imprime una dirección MAC con el formato AA:BB:CC:DD:EE:FF.
  inline void printMac(const uint8_t* mac) {
    for (int i = 0; i < 6; i++) {
      if (i) Serial.print(":");
      Serial.printf("%02X", mac[i]);
    }

    Serial.println();
  }

  // Muestra en el monitor serie los eventos del AP
  // y de la conexión al router.
  inline void handleWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
    switch (event) {

      // Se conecta un nuevo dispositivo al Access Point.
      case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
        logEvent("[WIFI] Nuevo dispositivo conectado");

        Serial.print("MAC: ");
        printMac(info.wifi_ap_staconnected.mac);

        Serial.printf("Total conectados: %d\n",
                      WiFi.softAPgetStationNum());
        break;

      // Se desconecta un dispositivo del Access Point.
      case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
        logEvent("[WIFI] Dispositivo desconectado");

        Serial.printf("Total conectados: %d\n",
                      WiFi.softAPgetStationNum());
        break;

      // El ESP32 obtiene una dirección IP del router.
      case ARDUINO_EVENT_WIFI_STA_GOT_IP:
        logEvent("[STA] CONECTADO");

        Serial.print("IP: ");
        Serial.println(WiFi.localIP());

        Serial.printf("Canal: %d\n", WiFi.channel());

        Serial.printf("NAT: %s\n",
                      WifiNAT::isEnabled() ? "ACTIVO" : "INACTIVO");
        break;

      // Se pierde la conexión con el router.
      case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
        logEvent("[STA] Desconectado del router.");
        break;

      default:
        break;
    }
  }

  // Intenta conectar a una red WiFi usando las credenciales guardadas.
  inline void connectStored() {
    String ssid, password;

    if (!WifiConfig::loadCredentials(ssid, password)) {
      Serial.println("No hay credenciales WiFi guardadas. Esperando configuración desde la web.");
      return;
    }

    Serial.print("Credenciales WiFi encontradas. Conectando a: ");
    Serial.println(ssid);

    WiFi.begin(ssid.c_str(), password.c_str());
  }

  // ---------------------------------------------------------------------
  // Conectividad WiFi
  // ---------------------------------------------------------------------

  // Devuelve true si el ESP32 está conectado al router principal.
  inline bool isConnected() {
    return WiFi.status() == WL_CONNECTED;
  }

  // Guarda las credenciales e inicia la conexión al router.
  inline WifiConnectResult connectTo(
    const String& ssid,
    const String& password
  ) {
    if (ssid.isEmpty()) return WifiConnectResult::EmptySsid;
    if (!WifiConfig::isValidPassword(password)) return WifiConnectResult::InvalidPassword;

    // Guarda las credenciales antes de iniciar la conexión.
    if (!WifiConfig::saveCredentials(ssid, password)) {
      return WifiConnectResult::SaveFailed;
    }

    // Habilita la reconexión automática si se pierde el enlace.
    WiFi.setAutoReconnect(true);

    WiFi.disconnect(false, false);
    WiFi.begin(ssid.c_str(), password.c_str());

    Serial.printf("[WIFI] Nueva conexión solicitada: SSID: %s\n",
                  ssid.c_str());

    return WifiConnectResult::Started;
  }

  // Desconecta el router y elimina las credenciales almacenadas.
  inline void disconnect() {
    Serial.println("[WIFI] Desconectando router...");

    // Desactiva NAT antes de desconectar.
    WifiNAT::disable();

    // Deshabilita la reconexión automática.
    WiFi.setAutoReconnect(false);

    // Desconecta STA sin apagar el Access Point.
    WiFi.disconnect(false, false);

    // Elimina las credenciales almacenadas en NVS.
    WifiConfig::clearCredentials();

    Serial.println("[WIFI] Credenciales eliminadas. Access Point permanece activo.");
  }

  // Configura e inicia el Access Point y la conexión STA.
  inline void init() {

    // Registra el controlador de eventos WiFi.
    WiFi.onEvent(handleWiFiEvent);

    // Configura el modo:
    // WIFI_OFF    : Desactiva completamente el módulo WiFi.
    // WIFI_STA    : Conecta el ESP32 a una red WiFi existente.
    // WIFI_AP     : Crea una red WiFi para conectar otros dispositivos.
    // WIFI_AP_STA : Crea una red propia y se conecta a otra red simultáneamente.
    if (!WiFi.mode(WIFI_AP_STA)) {
      Serial.println("ERROR: No se pudo iniciar el modo WiFi.");
      return;
    }

    // Configura la IP del Access Point antes de crearlo.
    if (!WiFi.softAPConfig(
          AP_LOCAL_IP, AP_GATEWAY, AP_SUBNET, AP_DNS1, AP_DNS2)) {
      Serial.println("ERROR: No se pudo configurar la IP del AP.");
      return;
    }

    // Inicia la red WiFi que emitirán los clientes.
    if (!WiFi.softAP(
          AP_SSID, AP_PASSWORD, AP_CHANNEL, false, AP_MAX_CLIENTS)) {
      Serial.println("ERROR: No se pudo iniciar el Access Point.");
      return;
    }

    Serial.println("Access Point iniciado.");
    Serial.print("SSID del AP: ");
    Serial.println(AP_SSID);
    Serial.print("IP del AP: ");
    Serial.println(WiFi.softAPIP());

    // Habilita la reconexión automática al router.
    WiFi.setAutoReconnect(true);

    // Inicia la conexión del ESP32 al router principal.
    connectStored();
  }

  // Supervisa periódicamente el estado de la red WiFi y NAT.
  inline void monitor() {

    // Controla el intervalo de comprobación.
    const unsigned long now = millis();

    if (now - lastStatusCheck < STATUS_CHECK_INTERVAL_MS) return;
    lastStatusCheck = now;

    // Habilita NAT al conectar y lo desactiva al perder la conexión.
    if (isConnected()) {
      WifiNAT::enable();
    } else {
      WifiNAT::disable();
    }
  }
}