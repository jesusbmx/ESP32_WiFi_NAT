
/*
 * WifiNAT.h
 * Administración de NAT / NAPT.
 *
 * Permite compartir la conexión a Internet del router
 * con los dispositivos conectados al Access Point.
 */

#pragma once

// Devuelve true si NAT está habilitado.
bool isNatEnabled();

// Habilita NAT para compartir Internet con los clientes del AP.
void enableWifiNAT();

// Desactiva NAT.
void disableWifiNAT();
