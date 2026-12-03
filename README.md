# Halow-nodes

Firmware para nodos sensores inalámbricos. Cada nodo es un ESP32-S3 que recibe eventos de una FPGA por SPI y los envía a un gateway por Wi-Fi HaLow (802.11ah), usando light sleep para reducir el consumo.

> **Estado:** en desarrollo. Este repositorio muestra un avance, no una versión terminada.

```
FPGA ──SPI──> ESP32-S3 ──SPI──> módulo HaLow MM6108 ~~802.11ah~~> Gateway
```

## Funcionamiento

1. El nodo busca el gateway por su SSID y se conecta con seguridad SAE (WPA3).
2. Cuando la FPGA tiene datos, pone `REQ` en alto y despierta al ESP32-S3.
3. El ESP32-S3 activa el SPI en modo esclavo y pone `READY` en alto cuando puede recibir.
4. Los eventos se guardan en una cola de 64 posiciones. Se descartan los que repiten el ID del evento anterior.
5. Cada evento se envía al gateway en una trama Ethernet, con hasta 5 intentos.
6. Si se pierde el enlace, el nodo se reconecta automáticamente y los eventos esperan en la cola. Si esta se llena, los eventos nuevos se descartan.

## Requisitos

- ESP32-S3 con un módulo HaLow Morse Micro MM6108 (por defecto, MM6108-MF16858)
- [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/v5.1.1/esp32s3/get-started/index.html) v5.1.1
- [mm-iot-esp32](https://github.com/Seeed-Studio/mm-iot-esp32) 2.6.4

## Conexiones

**FPGA (maestro) ↔ ESP32-S3 (esclavo)**: SPI modo 0

| Señal | GPIO | Dirección |
|-------|------|-----------|
| CS    | 10   | FPGA → ESP |
| MOSI  | 11   | FPGA → ESP |
| CLK   | 12   | FPGA → ESP |
| MISO  | 13   | ESP → FPGA (sin datos por ahora) |
| READY | 14   | ESP → FPGA |
| REQ   | 15   | FPGA → ESP |

Estos pines se definen en `components/fpga_spi/fpga_spi.h`.

**ESP32-S3 ↔ módulo HaLow** (se cambian en `menuconfig`)

| RESET_N | WAKE | IRQ | CS | BUSY | SCK | MISO | MOSI |
|---------|------|-----|----|------|-----|------|------|
| 1       | 2    | 3   | 4  | 5    | 7   | 8    | 9    |

## Instalación

El proyecto busca el SDK en `../../Libraries/mm-iot-esp32`, así que las carpetas deben quedar así:

```
workspace/
├── Libraries/
│   └── mm-iot-esp32/
└── projects/
    └── Halow-nodes/
```

Desde la carpeta `workspace`, en una terminal de ESP-IDF:

```bash
git clone https://github.com/Seeed-Studio/mm-iot-esp32.git Libraries/mm-iot-esp32
git clone https://github.com/AlessandroJair/Halow-nodes.git projects/Halow-nodes
cd projects/Halow-nodes
idf.py set-target esp32s3
idf.py menuconfig
```

Si usas otra ubicación, cambia la ruta en `CMakeLists.txt`.

### Configuración

`sdkconfig` no se incluye en el repositorio. Ajusta estas opciones en `menuconfig` (pulsa `/` para buscarlas por nombre):

| Opción | Valor |
|--------|-------|
| `COUNTRY_CODE` | Código del país donde opera el nodo (por defecto, `AU`) |
| `HALOW_SSID` | SSID del gateway |
| `HALOW_PASSWORD` | Contraseña del gateway (obligatoria para compilar) |
| `PM_ENABLE` | Activado |
| `FREERTOS_USE_TICKLESS_IDLE` | Activado |
| `FREERTOS_HZ` | `1000` |

### Compilar y grabar

Reemplaza `PUERTO` por el de tu placa, por ejemplo `COM5` o `/dev/ttyUSB0`:

```bash
idf.py -p PUERTO flash monitor
```

## Modos

Se eligen al compilar, con `MODE_SELECTED` en `main/main.c` y `TEST_MODE` en `main/mode_2.c`.

| `MODE_SELECTED` | `TEST_MODE` | Función |
|---|---|---|
| 1 | – | Operación normal |
| 2 | 1 | Prueba SPI: compara los datos de la FPGA con un patrón fijo y calcula la tasa de error de bits (BER) |
| 2 | 2 | Prueba HaLow: envía 100 paquetes al pulsar el botón en GPIO 0 y muestra RSSI y estadísticas de envío |

## Formato de la trama

Cada evento se envía en una trama de 33 bytes:

| Bytes | Contenido |
|-------|-----------|
| 0–5   | MAC de destino (gateway) |
| 6–11  | MAC de origen (nodo) |
| 12–13 | EtherType `0x88B5` |
| 14–32 | Evento de la FPGA (19 bytes; los primeros 13 bits son el ID) |

Por SPI, cada transacción es de 20 bytes: los 19 del evento y 1 de relleno.

El nodo también recibe comandos de 3 bytes del gateway y los guarda en una cola, pero todavía no los procesa.

## Estructura

```
main/                  Punto de entrada y modos
components/fpga_spi/   Recepción de eventos de la FPGA
components/halow/      Escaneo, conexión y envío por HaLow
components/protocol/   Constantes compartidas y opciones de menuconfig
tests/                 Pruebas de SPI y HaLow en la placa
```
