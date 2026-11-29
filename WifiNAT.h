#pragma once

/*
 * WifiNAT.h
 * Implementación de NAT / NAPT.
 *
 * Configura la interfaz STA como salida a Internet
 * y habilita NAPT en la interfaz del Access Point.
 */

#include <Arduino.h>
#include <WiFi.h>

#include <esp_netif.h>
#include <esp_err.h>

namespace WifiNAT {

  // Estado actual de NAT.
  inline bool natEnabled = false;

  // Obtiene la interfaz de red del Access Point.
  inline esp_netif_t* getAPInterface() {
    return esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  }

  // Muestra errores devueltos por ESP-IDF.
  inline void logEspError(const char* message, esp_err_t error) {
    Serial.print(message);
    Serial.println(esp_err_to_name(error));
  }

  // ---------------------------------------------------------------------
  // NAT
  // ---------------------------------------------------------------------

  // Devuelve true si NAT se habilitó correctamente.
  inline bool isEnabled() {
    return natEnabled;
  }

  // Habilita NAT para compartir la conexión del router
  // con los dispositivos conectados al Access Point.
  inline void enable() {

    // Evita habilitar NAT más de una vez o sin conexión STA.
    if (natEnabled || WiFi.status() != WL_CONNECTED) return;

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
  inline void disable() {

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