/*
 * ESP32 Network Manager
 * Archivo principal del proyecto.
 *
 * setup(): inicializa WiFi y servidor web.
 * loop(): atiende el servidor y supervisa la conexión/NAT.
 */

#include "WifiManager.h"
#include "HttpServer.h"

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("   ESP32 Network Manager");
  Serial.println("================================");

  // Inicializa WiFi AP + STA.
  initWifiManager();

  // Inicia el servidor HTTP.
  startHttpServer();
}

void loop() {
  // Atiende las peticiones del navegador.
  handleHttpServer();

  // Supervisa periódicamente el estado de la red WiFi.
  monitorWifi();
}
