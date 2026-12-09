# Flowtoys Connect Bridge Serial Module

This Chataigne module lets you control Flowtoys vision props (e.g. Vision club, Capsule 2.0) through a
Flowtoys Connect Bridge connected to your computer by USB. It offers the same parameters and commands as the
[OSC module](https://github.com/jonglissimo/Flowtoy-Connect-Bridge-OSC-Module), but uses the bridge's serial
text protocol instead of OSC, so no WiFi network is needed.

Requires bridge firmware 2.x (component protocol) from this repositories subfolder FlowtoysConnectBridgePIO.

## How to get the Bridge ready

1. Get or build a Flowtoys Connect Bridge
2. Upload bridge firmware 2.x
3. Connect the bridge to your computer with a USB cable

## How to work with this module?

1. Add the module (Hardware > Flowtoys Connect Bridge Serial Module).
2. Select the bridge's serial port in the module's **Port** parameter (115200 baud is preset).
3. Set **Number of groups** to the number of synced groups.
4. Use the values (Global group / Group N) or the commands (Mode, Mode + Adjust, Adjust, Color, Wake up, Power off, Sync).

Only the values that changed are sent, at the **Update Rate**. Changes made while the port is closed are sent as
soon as it opens. Enable **Log Incoming** to see what the bridge sends back (replies, feedback such as `rf.ok 0`,
and debug lines starting with `# `) in the Chataigne logger.

### Sync groups

Use the **Sync** triggers: Start (`sync.start`), Stop (`sync.stop`), Reset (`sync.clear`).

## Serial protocol used

One command per line (`\n`), 115200 baud. "Global group" is the bridge's `all` target, "Group N" is `groupN`.

| Module | Line sent |
|---|---|
| Page / Mode (1-based) | `group3.page 3`, `group3.mode 8` |
| Enable Adjust | `group3.adjust 1` |
| Brightness (× Max Brightness), Hue, Saturation, Speed, Density | `group3.brightness 0.5`, `group3.hue 0.25`, … |
| Wake up / Power off | `group3.wakeUp`, `all.powerOff` |
| Start / stop / reset sync | `sync.start`, `sync.stop`, `sync.clear` |

See the bridge firmware README for the full protocol.

Note: when a serial port is opened, ESP32 boards may reset. The bridge firmware only starts while button 1 is
held at boot, so keep it pressed (or re-power it) if the bridge goes back to sleep after connecting.
