/*
 * HttpServer.h
 * Funciones para iniciar y atender el servidor HTTP.
 *
 * Se usa el nombre HttpServer para evitar conflictos con la biblioteca
 * de Arduino llamada WebServer.h.
 */

#pragma once

// Registra las rutas HTTP e inicia el servidor. Debe llamarse desde setup().
void startHttpServer();

// Atiende las solicitudes entrantes. Debe llamarse desde loop().
void handleHttpServer();
