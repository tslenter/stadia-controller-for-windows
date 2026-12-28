**English** · [Nederlands](README.nl.md)

# Stadia Controller for Windows

Play Windows games wirelessly with a Stadia Controller and a dedicated USB puck. The puck sends Xbox 360 input directly to Windows. You can close the wizard before playing.

> [!IMPORTANT]
> **Your Stadia Controller must already have Google's Bluetooth firmware installed.**
> The original Wi-Fi mode is incompatible. The UF2 updates only the puck. [Google · Bluetooth](https://support.google.com/stadia/answer/13067284?hl=en)

[![Windows installer](docs/setup-en.svg)](https://github.com/tslenter/stadia-controller-for-windows/releases/download/v1.1/StadiaController-Windows-Setup-1.1.exe) [![UF2](docs/uf2-en.svg)](https://github.com/tslenter/stadia-controller-for-windows/releases/download/v1.1/Stadia-XInput-nRF52840-1.1.uf2)

**1.1** · Windows 10 / 11 · Offline setup includes the UF2 · [Manual](docs/Manual.md) · [SHA-256](downloads/SHA256SUMS)

The installer is unsigned. The wizard uses Edge or Chrome. No Steam client or Bluetooth adapter on the PC is required.

## Battery level · 1.1

Connect the puck to the wizard. The Stadia Controller battery percentage appears under the illustration on every step. The puck checks every 30 seconds and also accepts battery notifications. A warning appears at 20% or less. A dash means no current reading. The indicator runs in the wizard. Windows sees a wired Xbox controller.

Preview with simulated data.

![Offline wizard](docs/setup-en.png)

## Start playing

1. Install the suite. Connect a dedicated nRF52840 Pro Micro with a USB data cable.
2. Follow Firmware in the wizard. Copy the UF2 to the bootloader drive once. Skip this if the puck already runs 1.1.
3. Hold **Stadia + Y** for two seconds until the light pulses orange. The puck pairs automatically. Move a stick and check the report counter.
4. Test in the wizard or press **Win + R** and run `joy.cpl`.

| Control | Default |
| --- | --- |
| Stadia | Xbox Guide |
| Capture (square) | Win + Print Screen |
| Assistant (four dots) | Windows key |
| Sticks, triggers, D-pad and face buttons | Xbox 360 XInput |

## Button mapper

In step 04 Buttons, assign Capture and Assistant independently. Each supports Screenshot, the Windows key, a single USB keyboard key or Disabled. Choose Save to puck. Defaults restores the original selections in the wizard. Save again to keep them. Windows applies its keyboard layout. Vendor-specific Fn keys are outside the standard and some special keys need software support.

![Button mapper](docs/buttons-en.png)

## The USB puck

<img src="docs/puck.webp" width="240" alt="nRF52840 Pro Micro">

nRF52840 Pro Micro · 32.768 kHz · Adafruit UF2 · S140 6.1.1 · `0x26000`

One controller per puck. Flashing replaces the installed firmware. Check board compatibility first. Rumble, shortcuts and reconnection have been confirmed on physical hardware. The new battery display has been tested with simulated readings.

[3D case · MakerWorld](https://makerworld.com/nl/models/3561024-openpuck-dongle-case-slide-in-sled-magnets#profileId-4075187) · [Build](BUILD.md) · [AGPL-3.0](LICENSE)

Independent project based on [OpenPuck](https://github.com/safijari/openpuck) · [Stadia HID](https://github.com/larsenglund/stadia-s3-bridge/blob/main/docs/stadia-hid.md) · [GP2040-CE · MIT](Stadia/xinput_descriptors.h)
