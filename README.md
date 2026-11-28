# ESP32 WiFi NAT Manager

Convierte un ESP32 en un repetidor WiFi con NAT. Se conecta a tu router y crea su propia red; los dispositivos que se unan a esa red salen a Internet a través del router. Todo se administra desde una página web alojada en el propio ESP32.

```
Internet ── Router  ))) ESP32 )))  Tus dispositivos
                    (cliente + red propia con NAT)
```

## Requisitos

**Hardware:** una placa ESP32 con WiFi y un cable USB que transmita datos (no solo de carga).

**Software** (versiones con las que fue probado):

| Componente | Versión | Importante |
|---|---|---|
| Arduino IDE | 2.3.11 | [arduino.cc/en/software](https://www.arduino.cc/en/software) |
| Placas: **esp32 by Espressif Systems** | 3.3.12 | Debe ser la serie **3.x**. En la 2.x el código de NAT no compila. |
| Librería: **ArduinoJson** (Benoit Blanchon) | 7.4.3 | Debe ser la serie **7.x**. La 6.x no funciona. |

`WiFi`, `WebServer`, `Preferences` y `esp_netif` ya vienen incluidas en el paquete de placas esp32. No hay que instalar nada más.

## Instalación

1. **Instala Arduino IDE** desde el enlace de arriba.
2. **Instala el paquete de placas:** *Tools → Board → Boards Manager* (*Herramientas → Placa → Gestor de tarjetas*), busca `esp32` e instala **esp32 by Espressif Systems**, versión 3.3.12.
   Si no aparece, agrega esta URL en *File → Preferences → Additional boards manager URLs* y vuelve a buscar:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. **Instala la librería:** *Sketch → Include Library → Manage Libraries*, busca `ArduinoJson`, elige la de **Benoit Blanchon** e instala la **7.4.3**.
4. **Abre el proyecto:** abre `ESP32_WiFi_NAT.ino`.
   La carpeta debe llamarse exactamente `ESP32_WiFi_NAT` (igual que el `.ino`). Si descargaste el ZIP de GitHub, renómbrala y quita el `-main` del final.
5. **Selecciona la placa y el puerto:** *Tools → Board → esp32 → ESP32 Dev Module* (o la que corresponda a tu placa) y *Tools → Port* con el puerto de tu ESP32.
6. **Sube el programa** con el botón *Upload*. Si se queda en `Connecting...`, mantén presionado el botón **BOOT** de la placa hasta que empiece la carga.

## Uso

1. Conecta tu teléfono o PC a la red WiFi **`InternetDelBienestar`** (sin contraseña).
2. Abre **http://192.168.4.1** en el navegador.
3. Pulsa **Conectar a una red → Buscar**, elige tu router y escribe su contraseña (8 a 63 caracteres).
4. Al conectarse, el panel muestra **NAT: ACTIVO** y los dispositivos ya tienen Internet.
5. La red queda guardada: el ESP32 se reconecta solo después de reiniciarse.
6. Para olvidarla, pulsa **Desconectar** en el panel.

Opcional: abre el *Serial Monitor* a **115200 baudios** para ver el registro de eventos.

Notas:
- Solo funciona con routers de **2.4 GHz**. El ESP32 no soporta 5 GHz.
- Al conectarse al router, la red del ESP32 cambia al canal del router. El ESP32 tiene una sola radio.

## Configuración

Todo está en [Config.h](Config.h).

| Constante | Por defecto | Qué hace |
|---|---|---|
| `AP_SSID` | `InternetDelBienestar` | Nombre de la red que crea el ESP32 |
| `AP_PASSWORD` | `""` | Vacío = red abierta. Si pones una, debe tener 8 a 63 caracteres |
| `AP_CHANNEL` | `6` | Canal inicial de la red |
| `AP_MAX_CLIENTS` | `8` | Dispositivos simultáneos |
| `AP_LOCAL_IP` / `AP_GATEWAY` | `192.168.4.1` | Dirección del panel web |
| `AP_DNS1` / `AP_DNS2` | `0.0.0.0` / `8.8.8.8` | DNS que reciben los clientes |
| `STATUS_CHECK_INTERVAL_MS` | `3000` | Cada cuánto se revisa la conexión y el NAT |

## Archivos

| Archivo | Función |
|---|---|
| `ESP32_WiFi_NAT.ino` | Programa principal (`setup` y `loop`) |
| `WifiManager.*` | Red del ESP32, conexión al router y NAT |
| `WifiConfig.*` | Guarda y borra las credenciales en la memoria NVS |
| `HttpServer.*` | Servidor web y API REST (las rutas están listadas al inicio de `HttpServer.cpp`) |
| `WebPage.h` | HTML, CSS y JavaScript de las páginas |
| `Config.h` | Ajustes del proyecto |

## Problemas comunes

| Síntoma | Causa y solución |
|---|---|
| Error con `JsonDocument` o `to<JsonArray>` | Tienes ArduinoJson 6.x. Instala la 7.x. |
| Error con `esp_netif_napt_enable` | Tienes el paquete esp32 2.x. Actualiza a la 3.x. |
| No encuentra el puerto | Cable solo de carga, o falta el driver USB de tu placa (CP210x o CH340). |
| Se conecta a la red del ESP32 pero no hay Internet | Revisa que el panel diga **Router principal: CONECTADO** y **NAT: ACTIVO**. |
| No conecta al router | Contraseña incorrecta o router de 5 GHz. |
| El IDE pide renombrar la carpeta | El nombre de la carpeta debe coincidir con el `.ino`. |

## Seguridad

Pensado para uso personal o de pruebas. Antes de usarlo en un entorno real, ten en cuenta:

- La red del ESP32 es **abierta** por defecto. Cualquiera en su alcance puede conectarse y usar tu Internet.
- El panel y la API **no tienen autenticación**. Quien esté conectado a la red puede desconectar el router y borrar las credenciales guardadas.
- La contraseña de tu router viaja por **HTTP sin cifrar** desde el navegador hasta el ESP32.

Recomendación: define una contraseña en `AP_PASSWORD`.
