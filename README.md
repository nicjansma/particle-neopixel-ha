# Particle NeoPixel Home Assistant

A [Particle](https://www.particle.io/) IoT firmware that drives a 24-LED NeoPixel ring and integrates with [Home Assistant](https://www.home-assistant.io/) via MQTT auto-discovery.

## Features

- **5 independent LED gauges** -- each gauge controls a segment of the LED ring with its own LED count and color
- **Configurable colors** -- each gauge's color can be changed from Home Assistant using hex color codes
- **Brightness control** -- global brightness for the entire strip (0-255)
- **MQTT auto-discovery** -- entities automatically appear in Home Assistant
- **Watchdog timer** -- automatic recovery from hangs
- **Daily auto-reboot** -- prevents long-term memory issues

## Hardware

- Particle Photon
- 24-LED NeoPixel ring connected to pin D6

## Home Assistant Entities

The device registers 11 entities via MQTT discovery:

| Entity          | Type     | Range      | Description                          |
|-----------------|----------|------------|--------------------------------------|
| Gauge 1-5       | `number` | 0-24       | Number of LEDs for each gauge        |
| Gauge 1-5 Color | `text`   | Hex string | Color for each gauge (e.g. `FF0000`) |
| Brightness      | `number` | 0-255      | Global strip brightness              |

### Gauges

The 5 gauges fill LEDs sequentially around the ring. Gauge 1 starts at the configured pixel offset, Gauge 2 continues where Gauge 1 left off, and so on. The total LED count across all gauges is capped at 24.

Default colors:

| Gauge | Default Color     |
|-------|-------------------|
| 1     | Red (`FF0000`)    |
| 2     | Green (`00FF00`)  |
| 3     | Yellow (`FFFF00`) |
| 4     | Blue (`0000FF`)   |
| 5     | Purple (`800080`) |

### Color Format

Colors are specified as 6-character hex strings without a `#` prefix:

- `FF0000` -- Red
- `00FF00` -- Green
- `0000FF` -- Blue
- `FFFF00` -- Yellow
- `FF8000` -- Orange

## Configuration

Edit the constants at the top of `src/particle-neopixel-ha.ino`:

| Constant        | Default             | Description                         |
|-----------------|---------------------|-------------------------------------|
| `NUM_PIXELS`    | `24`                | Number of LEDs on the strip         |
| `PIXEL_OFFSET`  | `12`                | Starting LED position offset        |
| `BRIGHTNESS`    | `50`                | Default brightness (0-255)          |
| `NEOPIXEL_PIN`  | `6`                 | GPIO pin for the NeoPixel data line |
| `DEVICE_NAME`   | `particle_neopixel` | MQTT device identifier              |
| `FRIENDLY_NAME` | `Particle Neopixel` | Display name in Home Assistant      |
| `NUM_GAUGES`    | `5`                 | Number of gauge segments            |
| `MQTT_SERVER`   | `192.168.0.150`     | MQTT broker IP address              |
| `MQTT_PORT`     | `1883`              | MQTT broker port                    |

## MQTT Topics

All topics are under the `homeassistant/` prefix:

```text
homeassistant/number/particle_neopixel_gauge1/set      # Set gauge 1 LED count
homeassistant/number/particle_neopixel_gauge1/state    # Gauge 1 LED count state
homeassistant/text/particle_neopixel_gauge1_color/set  # Set gauge 1 color
homeassistant/text/particle_neopixel_gauge1_color/state # Gauge 1 color state
...
homeassistant/number/particle_neopixel_brightness/set   # Set brightness
homeassistant/number/particle_neopixel_brightness/state # Brightness state
```

## Dependencies

- [neopixel](https://github.com/technobly/Particle-NeoPixel) 1.0.4
- [MQTT](https://github.com/hirotakaster/MQTT) 0.4.32

## Building

Compile and flash using the [Particle CLI](https://docs.particle.io/getting-started/developer-tools/cli/):

```bash
particle compile photon
particle flash <device-name> target/3.3.1/photon/particle-neopixel-ha.bin
```

Or use [Particle Workbench](https://www.particle.io/workbench/) in VS Code.

## AI Disclosure

This project started as a fork of another project I had created in ~2016: [dht-logger](https://github.com/nicjansma/dht-logger)

I manually adapted that code to work on the NeoPixel LED ring, and added features to enable a single Home Assistant sensor to control how many LEDs were enabled.  All of this was done without any AI assistance (other than autocomplete).

After this proof-of-concept was working, I asked Claude (Opus 4.6) to update the project to handle multiple Home Assistant sensors, each controlling their own LED count and color.  I applied Claude's code generation, after careful review and testing.

Claude also wrote this `README.md`, with my review and editing.
