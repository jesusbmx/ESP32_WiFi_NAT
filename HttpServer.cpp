
/*
 * HttpServer.cpp
 * Servidor HTTP y API REST.
 *
 * Rutas:
 *   GET  /                    -> panel web principal.
 *   GET  /wifi                -> página para buscar redes y conectar.
 *   GET  /api/status          -> información del ESP32 en formato JSON.
 *   GET  /api/wifi/scan       -> estado/resultado del escaneo de redes.
 *                                Con ?start=1 inicia un escaneo nuevo.
 *   POST /api/wifi/connect    -> conecta al router indicado.
 *   POST /api/wifi/disconnect -> desconecta y olvida el router.
 */

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WebServer.h>

#include "Config.h"
#include "WifiConfig.h"
#include "WifiManager.h"
#include "HttpServer.h"
#include "WebPage.h"

namespace {

  WebServer server(80);

  // ---------------------------------------------------------------------
  // Respuestas
  // ---------------------------------------------------------------------

  // Envía un documento JSON.
  void sendJson(int code, const JsonDocument& doc) {
    String json;
    json.reserve(measureJson(doc));
    serializeJson(doc, json);
    server.send(code, "application/json; charset=utf-8", json);
  }

  // Envía {"status":"..."} con código 200.
  void sendStatus(const char* status) {
    JsonDocument doc;
    doc["status"] = status;

    sendJson(200, doc);
  }

  // Envía {"error":"..."} con el código HTTP indicado.
  void sendError(int code, const char* message) {
    JsonDocument doc;
    doc["error"] = message;

    sendJson(code, doc);
  }

  // Envía una página HTML: cabecera común + contenido propio de la página.
  // Se usa transferencia por bloques para enviar ambos desde flash sin
  // copiarlos a RAM.
  void sendPage(const char* page) {
    server.sendHeader("Cache-Control", "no-cache");
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html; charset=utf-8", "");
    server.sendContent_P(PAGE_HEAD);
    server.sendContent_P(page);
    server.sendContent("");  // Bloque final.
  }

  // ---------------------------------------------------------------------
  // Utilidades
  // ---------------------------------------------------------------------

  // Convierte millis() en tiempo de actividad legible.
  String getUptime() {
    const unsigned long total = millis() / 1000;

    const unsigned long days    = total / 86400;
    const unsigned long hours   = (total / 3600) % 24;
    const unsigned long minutes = (total / 60) % 60;
    const unsigned long seconds = total % 60;

    char buffer[48];

    if (days)
      snprintf(buffer, sizeof(buffer), "%lu d %lu h %lu min", days, hours, minutes);
    else if (hours)
      snprintf(buffer, sizeof(buffer), "%lu h %lu min", hours, minutes);
    else if (minutes)
      snprintf(buffer, sizeof(buffer), "%lu min %lu s", minutes, seconds);
    else
      snprintf(buffer, sizeof(buffer), "%lu segundos", seconds);

    return String(buffer);
  }

  // ---------------------------------------------------------------------
  // Páginas
  // ---------------------------------------------------------------------

  // GET /
  void handleRoot() {
    sendPage(INDEX_PAGE);
  }

  // GET /wifi
  void handleWiFiPage() {
    sendPage(WIFI_PAGE);
  }

  // Rutas inexistentes.
  void handleNotFound() {
    server.send(404, "text/plain; charset=utf-8",
                "404 - Recurso no encontrado");
  }

  // ---------------------------------------------------------------------
  // API
  // ---------------------------------------------------------------------

  // GET /api/status
  void handleStatus() {
    const bool connected = isStationConnected();

    JsonDocument doc;

    // Información del hardware.
    doc["model"] = ESP.getChipModel();
    doc["cpu"] = ESP.getChipCores();
    doc["freq"] = ESP.getCpuFreqMHz();
    doc["heap"] = ESP.getFreeHeap() / 1024;
    doc["flash"] = ESP.getFlashChipSize() / 1048576;

    // Información del sistema.
    doc["uptime"] = getUptime();

    // Información WiFi STA.
    doc["mac"] = WiFi.macAddress();
    doc["sta"] = connected ? "CONECTADO" : "DESCONECTADO";
    doc["ssid"] = connected ? WiFi.SSID() : "";
    doc["ip"] = WiFi.localIP().toString();
    doc["gateway"] = WiFi.gatewayIP().toString();
    doc["rssi"] = connected ? WiFi.RSSI() : 0;
    doc["channel"] = connected ? WiFi.channel() : 0;

    // Información del punto de acceso.
    doc["apssid"] = AP_SSID;
    doc["apip"] = WiFi.softAPIP().toString();
    doc["apmac"] = WiFi.softAPmacAddress();
    doc["clients"] = WiFi.softAPgetStationNum();
    doc["maxclients"] = AP_MAX_CLIENTS;

    // Estado de NAT.
    doc["nat"] = isNatEnabled() ? "ACTIVO" : "INACTIVO";

    sendJson(200, doc);
  }

  // GET /api/wifi/scan[?start=1]
  void handleWiFiScan() {
    const int scanResult = WiFi.scanComplete();

    // El escaneo todavía está en proceso.
    if (scanResult == WIFI_SCAN_RUNNING) {
      sendStatus("scanning");
      return;
    }

    // Con ?start=1 se descartan los resultados anteriores y se inicia un
    // escaneo nuevo, para no mostrar redes de una visita previa.
    // También se inicia uno cuando no existe ningún escaneo activo.
    if (server.hasArg("start") || scanResult == WIFI_SCAN_FAILED) {
      WiFi.scanDelete();
      WiFi.scanNetworks(true, false);

      sendStatus("scanning");
      return;
    }

    // Escaneo terminado: construir la respuesta con las redes encontradas.
    JsonDocument doc;

    doc["status"] = "completed";

    JsonArray networks = doc["networks"].to<JsonArray>();

    for (int i = 0; i < scanResult; i++) {
      JsonObject network = networks.add<JsonObject>();
      network["ssid"] = WiFi.SSID(i);
      network["rssi"] = WiFi.RSSI(i);
      network["channel"] = WiFi.channel(i);
      network["encryption"] = (int)WiFi.encryptionType(i);
    }

    sendJson(200, doc);

    // Liberar memoria del escaneo.
    WiFi.scanDelete();
  }

  // POST /api/wifi/connect
  void handleWiFiConnect() {
    if (!server.hasArg("plain")) {
      sendError(400, "Falta el cuerpo JSON.");
      return;
    }

    JsonDocument doc;

    if (deserializeJson(doc, server.arg("plain"))) {
      sendError(400, "JSON inválido.");
      return;
    }

    const String ssid = doc["ssid"] | "";
    const String password = doc["password"] | "";

    switch (connectToWiFi(ssid, password)) {
      case ConnectResult::Started:
        sendStatus("connecting");
        break;

      case ConnectResult::EmptySsid:
        sendError(400, "SSID requerido.");
        break;

      case ConnectResult::InvalidPassword:
        sendError(400, "Contraseña inválida.");
        break;

      case ConnectResult::SaveFailed:
        sendError(500, "No se pudieron guardar las credenciales.");
        break;
    }
  }

  // POST /api/wifi/disconnect
  void handleWiFiDisconnect() {
    // Desconecta el router y elimina las credenciales.
    disconnectWiFi();

    sendStatus("disconnected");

    Serial.println("[API] Solicitud de desconexion WiFi recibida.");
  }

}

// Inicializa el servidor HTTP.
void startHttpServer() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/wifi", HTTP_GET, handleWiFiPage);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/wifi/scan", HTTP_GET, handleWiFiScan);
  server.on("/api/wifi/connect", HTTP_POST, handleWiFiConnect);
  server.on("/api/wifi/disconnect", HTTP_POST, handleWiFiDisconnect);
  server.onNotFound(handleNotFound);

  server.begin();

  Serial.println("Servidor HTTP iniciado.");
  Serial.println("Abre http://192.168.4.1 desde un dispositivo conectado al AP.");
}

// Procesa solicitudes HTTP.
void handleHttpServer() {
  server.handleClient();
}
