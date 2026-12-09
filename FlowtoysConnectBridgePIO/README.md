# Flowtoys Connect Bridge (PlatformIO)

Firmware for the Flowtoys Connect Bridge (ESP32 Feather + nRF24 daughter board). It controls
Flowtoys Connect props over radio, driven from Serial, OSC, Art-Net or BLE.

The code is structured like the [BLIP firmware](https://github.com/Golden-Geek/BLIP):
a tree of components, each with named parameters and commands, compiled as one unity build
with features selected per board in `configs/*.ini`.

## Build / flash

```
pio run -e bridge_reva1 -t upload      # REV-A1 daughter board (3 LEDs, 3 buttons)
pio run -e bridge_v1 -t upload         # original board (2 LEDs, 2 buttons)
pio run -e bridge_reva1_ble -t upload  # REV-A1 + Bluetooth LE (huge_app partition)
pio device monitor
```

## Layout

```
platformio.ini                   extra_configs, default env
configs/components.ini           feature blocks: -D USE_xxx and their libraries
configs/boards.ini               [env:...] per board: features + pins
lib/RF24/                        bundled RF24 library (FAILURE_HANDLING on, SPI clock RF24_SPI_SPEED_HZ)
src/UnityIncludes.h / .cpp       unity build: all headers / all implementation files
src/main.cpp                     RootComponent setup / update
src/RootComponent.*              owns the top-level components, routes commands
src/Common/                      var, ParamInfo, Settings (NVS), string parsing, helpers
src/Component/Component.*        component base: tree, params, commands, feedback
src/Component/components/
  settings/                      device name, factory reset
  communication/                 CommunicationComponent + serial/, osc/, ble/
  wifi/                          station with hotspot fallback
  flowtoys/                      radio (rf), sync, groups (all, public.*, groupN)
  artnet/                        Art-Net receiver
  io/buttons/                    push buttons
  statusleds/                    APA102 status LEDs
```

To add a feature: create `src/Component/components/<area>/<Name>Component.h/.cpp`, include
both in `UnityIncludes.h/.cpp` behind a `USE_xxx` flag, add a block to `configs/components.ini`
and add the component to `RootComponent` (or to a parent component).

## Protocol

Every component has a path (`wifi`, `rf`, `public.orange`, `group3`), parameters and
commands. Serial and OSC use the same paths:

| | Serial / BLE (one line, `\n`) | OSC (UDP 9000) |
|---|---|---|
| set a parameter | `group3.brightness 0.5` | `/group3/brightness 0.5` |
| query a parameter | `group3.brightness` | `/group3/brightness` |
| command with arguments | `group3.pattern 3,8` | `/group3/pattern 3 8` |
| list parameters | `group3.params` | `/group3/params` |

Replies have the same form (`group3.brightness 0.5`) and go back to the client that asked;
OSC replies go to the sender's IP on `osc.remotePort` (default 12000). Errors reply
`error <path>,<reason>`. Parameters marked *feedback* are sent to every client when they
change. Serial debug output lines start with `# `.

Units: `page` / `mode` are 1-based, all adjust values are 0..1, booleans are 0/1.
Text parameters (ssid, pass, deviceName) take the rest of the line, so they may contain commas.

### Groups

Targets: `all` (every group), `public.orange|green|aqua|blue|purple`, `group1` … `groupN`
(private groups learned with sync, in sync order; `sync.list` shows their radio ids).

| Parameter | Range |
|---|---|
| `page`, `mode` | 1..16, 1..64 |
| `adjust` | 0/1, enables hue / saturation / brightness / speed / density |
| `hue`, `saturation`, `brightness`, `speed`, `density` | 0..1 |
| `lfo` | 0/1, `lfo1` … `lfo4` 0..1 |
| `id` | radio group id (read only) |

| Command | |
|---|---|
| `pattern <page>,<mode>` | switch pattern |
| `color <hue>,<sat>,<brightness>` | set the adjusts and enable adjust |
| `rgb <r>,<g>,<b>` | solid colour (page 3 / mode 8) from RGB 0..1 |
| `wakeUp`, `powerOff` | |

Only the values you send change. A group starts transmitting after its first command and
then keeps re-sending its state every second.

### Other components

| Path | Parameters | Commands |
|---|---|---|
| *(root)* | | `info` → `info <name>,<version>,<board>,<id>`, `restart`, `sleep` |
| `settings` | `deviceName` | `factoryReset` |
| `sync` | `active` (fb), `timeout`, `groups` (fb) | `start [seconds]`, `stop`, `clear`, `list` |
| `rf` | `ok` (fb), `failures` (fb), `power` min/low/high/max | `reinit` |
| `wifi` | `enabled`, `ssid`, `pass`, `state` (fb), `ip` (fb) | `connect` |
| `osc` | `enabled`, `port`, `remotePort`, `hostname` | |
| `artnet` | `enabled`, `universe`, `channel`, `layout` rgb/pattern, `target` private/public, `brightness` | |
| `ble` | `enabled`, `connected` (fb) | |
| `leds` | `brightness` 0..255 | |
| `buttons` | | events: `buttons.event <index>,<event>` (fb) |

Parameters of `settings`, `wifi`, `osc`, `artnet`, `ble`, `leds` and `rf.power` are saved in
flash. Changing `wifi.ssid` / `wifi.pass` reconnects automatically.

### Art-Net

The bridge listens on UDP 6454 and answers ArtPoll, so it shows up in consoles and media
servers. Starting at `artnet.universe` / `artnet.channel`, each group of `artnet.target`
(private groups in sync order, or the 5 public groups) uses a block of channels; blocks may
continue into the next two universes.

- `layout rgb`, 3 channels per group: red, green, blue → solid colour.
- `layout pattern`, 8 channels per group: page, mode, adjust (≥128 = on), hue, saturation,
  brightness, speed, density.

`artnet.brightness` scales the brightness of everything received over Art-Net.

## Radio fault handling

- At most 3 payloads are read per loop (the RX FIFO size), so a stuck MISO line can't hang the loop.
- Once a second the radio configuration is read back (address width, channel, data rate, CRC).
  A missing / badly connected module or one that reset after a brownout fails this check.
- Write timeouts (`failureDetected`) also mark the radio as failed.
- While failed, `rf.ok` is 0, the radio is re-initialised with backoff (0.5 s to 5 s) and the
  last status LED blinks red.
- The loop task watchdog reboots the board if `loop()` stops running for 5 s.
