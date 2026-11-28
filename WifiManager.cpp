
/*
 * WifiManager.cpp
 * Implementación de la conectividad WiFi y NAT.
 */

#include "Config.h"
#include "WifiConfig.h"
#include "WifiManager.h"

#include <WiFi.h>
#include <esp_netif.h>
#include <esp_err.h>

// Elementos privados de este archivo.
namespace {

  // Estado de NAT y control del intervalo de supervisión.
  bool natEnabled = false;
  unsigned long lastStatusCheck = 0;

  // Imprime un separador seguido del título de un evento.
  void logEvent(const char* title) {
    Serial.println("--------------------------------");
    Serial.println(title);
  }

  // Imprime una dirección MAC con el formato AA:BB:CC:DD:EE:FF.
  void printMac(const uint8_t* mac) {
    for (int i = 0; i < 6; i++) {
      if (i) Serial.print(":");
      Serial.printf("%02X", mac[i]);
    }
    Serial.println();
  }

  // Obtiene la interfaz de red del Access Point.
  esp_netif_t* getAPInterface() {
    return esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  }

  // Muestra errores devueltos por ESP-IDF.
  void logEspError(const char* message, esp_err_t error) {
    Serial.print(message);
    Serial.println(esp_err_to_name(error));
  }

  // Muestra en el monitor serie los eventos del AP y de la conexión al router.
  void handleWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
    switch (event) {

      case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
        logEvent("[WIFI] Nuevo dispositivo conectado");

        Serial.print("MAC: ");
        printMac(info.wifi_ap_staconnected.mac);

        Serial.printf("Total conectados: %d\n", WiFi.softAPgetStationNum());
        break;

      case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
        logEvent("[WIFI] Dispositivo desconectado");

        Serial.printf("Total conectados: %d\n", WiFi.softAPgetStationNum());
        break;

      case ARDUINO_EVENT_WIFI_STA_GOT_IP:
        logEvent("[STA] CONECTADO");

        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
        Serial.printf("Canal: %d\n", WiFi.channel());
        Serial.printf("NAT: %s\n", natEnabled ? "ACTIVO" : "INACTIVO");
        break;

      case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
        logEvent("[STA] Desconectado del router.");
        break;

      default:
        break;
    }
  }

  // Intenta conectar a una red WiFi usando las credenciales guardadas.
  void connectStoredWiFi() {
    String ssid, password;

    if (!loadWiFiCredentials(ssid, password)) {
      Serial.println("No hay credenciales WiFi guardadas. Esperando configuración desde la web.");
      return;
    }

    Serial.print("Credenciales WiFi encontradas. Conectando a: ");
    Serial.println(ssid);

    WiFi.begin(ssid.c_str(), password.c_str());
  }

  // Habilita NAT para compartir la conexión del router con los clientes AP.
  void enableNAT() {
    // Evita habilitar NAT más de una vez o sin conexión STA.
    if (natEnabled || !isStationConnected()) return;

    // Obtiene las interfaces de red creadas por el framework WiFi.
    esp_netif_t* apNetif = getAPInterface();
    esp_netif_t* staNetif =
      esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");

    if (!apNetif || !staNetif) {
      Serial.println("ERROR NAT: No se encontraron las interfaces AP/STA.");
      return;
    }

    // Define la interfaz STA como ruta de salida predeterminada.
    esp_err_t result = esp_netif_set_default_netif(staNetif);

    if (result != ESP_OK) {
      logEspError("Error configurando la ruta de salida: ", result);
      return;
    }

    // Activa NAPT en la interfaz AP para permitir compartir la conexión.
    result = esp_netif_napt_enable(apNetif);

    if (result != ESP_OK) {
      logEspError("Error activando NAT: ", result);
      return;
    }

    natEnabled = true;
    Serial.println("[NAT] ACTIVADO CORRECTAMENTE");
  }

  // Desactiva NAT para detener el uso compartido de Internet.
  void disableNAT() {
    // Evita desactivar NAT si ya está inactivo.
    if (!natEnabled) return;

    // Obtiene la interfaz de red del Access Point.
    esp_netif_t* apNetif = getAPInterface();

    if (!apNetif) {
      Serial.println("ERROR NAT: No se encontró la interfaz AP.");
      return;
    }

    // Desactiva NAPT.
    const esp_err_t result = esp_netif_napt_disable(apNetif);

    if (result != ESP_OK) {
      logEspError("Error desactivando NAT: ", result);
      return;
    }

    natEnabled = false;
    Serial.println("[NAT] DESACTIVADO");
  }

}

// Devuelve true si el ESP32 está conectado al router principal.
bool isStationConnected() {
  return WiFi.status() == WL_CONNECTED;
}

// Devuelve true si NAT se habilitó correctamente.
bool isNatEnabled() {
  return natEnabled;
}

// Guarda las credenciales e inicia la conexión al router.
ConnectResult connectToWiFi(const String& ssid, const String& password) {
  if (ssid.isEmpty()) return ConnectResult::EmptySsid;
  if (!isValidPassword(password)) return ConnectResult::InvalidPassword;

  // Guarda las credenciales antes de iniciar la conexión.
  if (!saveWiFiCredentials(ssid, password)) {
    return ConnectResult::SaveFailed;
  }

  // Habilita la reconexión automática si se pierde el enlace.
  WiFi.setAutoReconnect(true);

  WiFi.disconnect(false, false);
  WiFi.begin(ssid.c_str(), password.c_str());

  Serial.printf("[WIFI] Nueva conexión solicitada: SSID: %s\n", ssid.c_str());

  return ConnectResult::Started;
}

// Desconecta el router y elimina las credenciales almacenadas.
void disconnectWiFi() {
  Serial.println("[WIFI] Desconectando router...");

  // Desactiva NAT antes de desconectar.
  disableNAT();

  // Deshabilita la reconexión automática.
  WiFi.setAutoReconnect(false);

  // Desconecta STA sin apagar el Access Point ni borrar
  // las credenciales internas de WiFi antes de nuestra limpieza.
  WiFi.disconnect(false, false);

  // Elimina las credenciales almacenadas en NVS.
  clearWiFiCredentials();

  Serial.println("[WIFI] Credenciales eliminadas. Access Point permanece activo.");
}

// Configura e inicia el Access Point y la conexión STA.
void initWifiManager() {
  // Registra el controlador de eventos WiFi.
  WiFi.onEvent(handleWiFiEvent);

  // Permite que el ESP32 trabaje como cliente WiFi y como Access Point.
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
  connectStoredWiFi();
}

// Supervisa periódicamente el estado de la red WiFi y NAT.
void monitorWifi() {
  // Controla el intervalo de comprobación.
  const unsigned long now = millis();

  if (now - lastStatusCheck < STATUS_CHECK_INTERVAL_MS) return;
  lastStatusCheck = now;

  // Habilita NAT al conectar y lo desactiva al perder la conexión.
  if (isStationConnected()) {
    enableNAT();
  } else {
    disableNAT();
  }
}
