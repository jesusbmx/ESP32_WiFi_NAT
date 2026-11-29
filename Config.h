/*
 * Config.h
 * Configuración general del proyecto.
 *
 * Centraliza aquí los datos de las redes y los parámetros del Access Point.
 */

#pragma once

#include <Arduino.h>
#include <WiFi.h>

// Red inalámbrica que publicará el ESP32 (modo AP).
static const char* const AP_SSID = "InternetDelBienestar";
static const char* const AP_PASSWORD = "12345678";

// Parámetros del Access Point.
static constexpr uint8_t AP_CHANNEL = 6;
static constexpr uint8_t AP_MAX_CLIENTS = 8;

// Direccionamiento IP del Access Point.
static const IPAddress AP_LOCAL_IP(192, 168, 4, 1);
static const IPAddress AP_GATEWAY(192, 168, 4, 1);
static const IPAddress AP_SUBNET(255, 255, 255, 0);

// DNS entregados a los clientes del Access Point. Sin Portal Cautivo
static const IPAddress AP_DNS1(0, 0, 0, 0);
static const IPAddress AP_DNS2(8, 8, 8, 8);

// Longitud permitida para la contraseña de una red WiFi protegida.
// Una red abierta no usa contraseña.
static constexpr size_t WIFI_PASSWORD_MIN_LENGTH = 8;
static constexpr size_t WIFI_PASSWORD_MAX_LENGTH = 63;

// Intervalo de supervisión de la red.
static constexpr unsigned long STATUS_CHECK_INTERVAL_MS = 3000;
