# Frekvens ESPHome Config

ESPHome external components and configuration for driving an **IKEA Frekvens 16×16 LED matrix** with Home Assistant integration, Conway's Game of Life (24 Life-like rulesets), a clock page, text pages, brightness dimming, and custom pixel frames.

## Components

- `components/frekvens_panel` — Standalone `display` platform for the IKEA Frekvens shift-register LED panel (no `Adafruit_GFX`, `Wire`, or `SPI` dependencies; 32-byte framebuffer per 16×16 panel; supports `num_panels` and ESPHome `rotation`).
- `components/game_of_life` — Cellular automaton engine supporting 24 standard B/S rulesets, configurable edge behavior (`Wrap`, `Always On`, `Always Off`), frame capture from the display, and loading frames from binary or hex strings.

## Default Wiring (ESP8266)

All pins can be overridden in the `substitutions:` block of `frekvens-cube.yaml`.

| Function | Default Pin |
| --- | --- |
| Panel Latch (`LA`) | `GPIO0` |
| Panel Clock (`CLK`) | `GPIO4` |
| Panel Data (`DA`) | `GPIO5` |
| Panel Enable / PWM Brightness (`EN`) | `GPIO12` (inverted) |
| Change Mode Button | `GPIO16` |
| Power / Dim Button | `GPIO14` |

## Quick Start

1. Copy the example secrets file and fill in your credentials:
   ```bash
   cp secrets.yaml.example secrets.yaml
   ```
   Generate a Home Assistant API encryption key with:
   ```bash
   openssl rand -base64 32
   ```
2. Adjust `substitutions:` at the top of `frekvens-cube.yaml` (device name, timezone, GPIO pins) if needed.
3. Compile and flash with ESPHome:
   ```bash
   esphome run frekvens-cube.yaml
   ```

> **Note:** The config uses Google Fonts (`gfonts://Tiny5`), which ESPHome downloads automatically at compile time. You can swap `font:` to a local `.ttf` file (such as `04B03.ttf`) if you prefer.

### Using as a Remote External Component

You can also reference just the components directly from another ESPHome config:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/<your-user>/Frekvens-ESPHome-Config
    components: [frekvens_panel, game_of_life]
```

## Physical Button Controls

- **Mode button (`GPIO16`)**:
  - **Single click**: Resume Game of Life if paused on `page0`, otherwise advance to the next page.
  - **Double click**: Resume Game of Life and advance to the next page.
  - **Long press (≥ 0.6s)**: Randomize Game of Life when on `page0`, or capture the currently displayed page into Game of Life and start simulating it.
- **Power button (`GPIO14`)**:
  - **Short click**: Toggle brightness on/off.
  - **Press & hold**: Smoothly dim brightness up (when off) or down (when on).

## Sending Custom Pixel Art from Home Assistant

The device exposes the Home Assistant action `esphome.frekvens_cube_set_pixel_data` (name varies with your `name` substitution):

```yaml
action: esphome.frekvens_cube_set_pixel_data
data:
  # Accepts either 64 hex chars (MSB-first, row-major) or 256 '0'/'1' chars (whitespace ignored)
  pixels: >-
    0000000000000000000000000000000000000000000000000000000000000000
```

Calling this action pauses Game of Life, switches to `page0`, and renders the frame immediately.
