# Technaid TechStim Peripheral Firmware

Zephyr firmware for the Technaid TechStim ESP32-C5 peripheral node. The
application connects to Wi-Fi, communicates with an MQTT broker, exposes
stimulation hardware through GPIO and ADC peripherals, and provides an
MCUboot-based firmware update image.

## Hardware

- Board: `techstim/esp32c5/hpcore`
- SoC: ESP32-C5 HP core
- Flash: 8 MB
- PSRAM: 8 MB
- Console and shell: USB serial
- Interfaces: Wi-Fi, I2C, SPI, UART, ADC, GPIO, and USB Serial/JTAG
- I/O:
  - Yellow/board LED
  - Boot button
  - HV_OUT0 through HV_OUT3 outputs

The board and peripheral pin assignments are defined by the devicetree files
under [`boards/`](boards/).

## Features

- DHCP over IPv4 and connection management
- Wi-Fi station connection and credential persistence
- Wi-Fi, network, and I2C shell commands
- MQTT publishing and command subscriptions
- Device descriptor and parameter reporting
- Status, mode, and target MQTT information
- MCUboot firmware update support
- GPIO, LED, and stimulation output support
- Stack, logging, and debugging configuration

## Requirements

- A Zephyr development environment with `west` installed
- The ESP32-C5 toolchain and related Zephyr dependencies
- USB access to the TechStim board
- A Wi-Fi network
- An MQTT broker

The board-specific documentation is available in
[`boards/technaid/techstim_esp32c5/doc/index.rst`](boards/technaid/techstim_esp32c5/doc/index.rst).

## Configuration

Create a `.env` file in the repository root to configure Wi-Fi and the MQTT
broker. This file is ignored by Git.

```dotenv
WIFI_SSID=your_wifi_network
WIFI_PASSWORD=your_wifi_password
MQTT_BROKER=192.0.2.10
```

`CMakeLists.txt` loads the `.env` file into the CMake environment before the
application is configured. The corresponding Kconfig defaults are defined in
[`Kconfig`](Kconfig):

| Setting | Default |
| --- | --- |
| `CONFIG_WIFI_SSID` | `WIFI_SSID`, or `zephyr` |
| `CONFIG_WIFI_PASSWORD` | `WIFI_PASSWORD`, or a development password |
| `CONFIG_WIFI_SECURITY_TYPE` | `WIFI_SECURITY_TYPE_PSK` |
| `CONFIG_NET_SAMPLE_MQTT_BROKER_HOSTNAME` | `MQTT_BROKER`, or `test.mosquitto.org` |
| `CONFIG_NET_SAMPLE_MQTT_BROKER_PORT` | `1883` |
| `CONFIG_NET_SAMPLE_MQTT_PUB_TOPIC` | `technaid_sl/techstim` |
| `CONFIG_NET_SAMPLE_MQTT_SUB_TOPIC_CMD` | `technaid_sl/techstim` |
| `CONFIG_NET_SAMPLE_MQTT_PUBLISH_INTERVAL` | `10` seconds |
| `CONFIG_NET_SAMPLE_MQTT_QOS` | QoS 1 |

The values can also be overridden by normal Zephyr Kconfig configuration. Do
not commit real Wi-Fi credentials or broker credentials to the repository.

## Building

Build through sysbuild so that MCUboot is included:

```sh
west build -p always -b techstim/esp32c5/hpcore --sysbuild
```

For an existing build directory, rebuild with:

```sh
west build
```

The debug configuration can be added when debugging a build:

```sh
west build -p always -b techstim/esp32c5/hpcore --sysbuild \
  -- -DOVERLAY_CONFIG=overlay-debug.conf
```

Build output is placed in `build/` by default. The application image and
MCUboot image are generated as part of the sysbuild.

## Flashing

Connect the board and run:

```sh
west flash
```

MCUboot is enabled in overwrite-only mode through [`sysbuild.conf`](sysbuild.conf).
Use the board's USB Serial/JTAG mode or boot controls if the normal runner
cannot detect or enter the device.

## Serial console

Open the serial console on the platform's USB serial device. The shell prompt
is:

```text
techstim-uart:~$
```

Useful shell groups include network commands and I2C commands:

```text
net iface
net dns
wifi scan
i2c scan I2C_0
```

The exact command availability depends on the compiled shell and device
configuration.

## MQTT topics

The firmware uses the serial number `pu2` in its current topic and client
definitions. The publish paths are:

```text
technaid_sl/techstim/pu2/info/status
technaid_sl/techstim/pu2/info/mode
technaid_sl/techstim/pu2/info/targets
technaid_sl/techstim/pu2/device_descriptor
technaid_sl/techstim/pu2/parameters
```

It subscribes to status topics for peripheral units:

```text
technaid_sl/techstim/cu1/info/status
technaid_sl/techstim/cu2/info/status
technaid_sl/techstim/cu3/info/status
technaid_sl/techstim/cu4/info/status
```

The MQTT publish interval and topic base can be changed through Kconfig. The
topic payload and device descriptor formats are implemented in
[`src/mqtt_client.c`](src/mqtt_client.c) and [`src/config.h`](src/config.h).

## Firmware layout

```text
src/                 Application, Wi-Fi, networking, and MQTT sources
include/             Shared network declarations
boards/              Board and connector devicetree definitions
dts/bindings/        Custom Zephyr devicetree bindings
sysbuild/            MCUboot and sysbuild configuration
Kconfig              Application configuration options
prj.conf             Application feature configuration
sysbuild.conf        MCUboot sysbuild configuration
```