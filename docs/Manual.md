# STADIA CONTROLLER FOR WINDOWS   /   1.4
Offline setup for Windows 10 and 11 • Edge or Chrome

## 01   CHECK YOUR HARDWARE

You need a Stadia Controller already running Google's Bluetooth firmware. The original Wi-Fi firmware cannot connect. This package does not convert or update your controller.

Use a separate nRF52840 Pro Micro with a 32.768 kHz crystal, Adafruit UF2 bootloader, S140 6.1.2 and application offset 0x26000. Use a USB data cable. Check the board documentation and INFO_UF2.TXT. Stop if compatibility is uncertain. Save your previous firmware and settings before flashing.

## 02   INSTALL ON THE PUCK

If your puck already runs 1.4, skip flashing. Setup installs files only.
For an existing Stadia puck, connect its USB serial port in step 1 and select Enter DFU mode in step 2. Unplug other pucks if uncertain.
For a new compatible board, double-tap its reset button. On boards without a button, briefly bridge the pads marked RST and GND twice in quick succession if your board supports double reset. Avoid RAW, B+ and VCC.
Copy Stadia-XInput-nRF52840-1.4.uf2 to the new drive containing INFO_UF2.TXT. Wait for the drive to disappear. Reconnect in the wizard after restart. Never copy this UF2 to the controller itself.

## 03   PAIR ONE CONTROLLER

Disconnect the controller from other Bluetooth hosts. Hold Stadia + Y for 2 seconds until orange pulses. The puck scans automatically. Do not pair through Windows. A steady white light indicates a connection. Confirm the wizard shows a connected controller and the input count changes as you move a stick.
To change controllers, switch off the old one, wait for disconnection and choose Find another controller. This clears the saved address. Pair the new one immediately.

BATTERY LEVEL

Install the 1.4 suite and flash the included 1.4 UF2 to the puck. On Windows x64, select “Battery in taskbar (x64, start at sign-in)” during setup. You can also launch Stadia Battery from Start. The number near the clock stays visible when you close the wizard. Check hidden icons if needed. Click the icon to change startup or exit.

The puck normally reads the battery every 30 seconds. Green starts at 20%, orange covers 10–19%, red means below 10%. At 100% the app shows Full. A dash means no confirmed reading. The puck checks the first reading and changes over five percentage points twice. For an unexpected value, connect in the wizard and select Battery details → Read again. Compare the last Bluetooth reading with any recent notification. If the latest notification and reading differ by more than five points, the display waits for agreement or for the notification to expire. Repeated readings of 10% remain 10%.

Connect wirelessly first, then attach a USB-C wall charger. Check the wizard or hover over the tray icon. A direct Bluetooth charging status takes priority. Otherwise, two increases within ten minutes without a drop show “Probably charging”. Equal readings are fine. This estimate clears on a decrease, disconnect, stale data or ten minutes without another rise. Unknown does not rule out charging. If stuck at 10%, compare the two values under Battery details before and after charging and reconnecting.

## 04   BUTTON MAPPER

Step 04 lets you change the centre Stadia button. Choose Xbox Guide (default), Steam, Xbox Game Bar (Win + G), Windows, Screenshot, a keyboard key or Disabled. Only Guide sends the Xbox Guide signal. Steam requires Steam installed and Stadia Battery running on Windows x64. Start the taskbar app from Start or enable it at sign-in. These choices affect Windows input only. The controller handles pairing and power itself.

In step 04 Buttons, assign Capture and Assistant independently. Each supports Screenshot, the Windows key, a single USB keyboard key or Disabled. Choose Save to puck. Defaults restores the original selections in the wizard. Save again to keep them. Windows applies its keyboard layout. Vendor-specific Fn keys are outside the standard and some special keys need software support.

## 05   PLAY

Press A in Test and select the responding gamepad. Verify both sticks, buttons and vibration. Alternatively use Win + R, joy.cpl, Properties. Seeing an Xbox device alone does not confirm the Bluetooth link. Vibration requires browser and driver support. By default, Capture sends Win + Print Screen. Assistant sends the Windows key. Stadia sends Guide. Close the wizard before playing.

## TROUBLESHOOTING

No serial port? Use a data cable, close other serial tools and try Edge or Chrome. A blank board has no Stadia port until flashed. For advanced diagnostics use 115200 baud and a newline after STATUS, PAIR (when disconnected) or DFU. Close the wizard before using a terminal.
Uninstall via Windows Settings > Apps. Uninstalling leaves the puck firmware intact.
