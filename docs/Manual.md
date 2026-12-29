# STADIA CONTROLLER FOR WINDOWS   /   1.9
Offline setup for Windows 10 and 11 • Edge or Chrome

## 01   CHECK YOUR HARDWARE

You need a Stadia Controller already running Google's Bluetooth firmware. The original Wi-Fi firmware cannot connect. This package does not convert or update your controller.

Use a separate nRF52840 Pro Micro with a 32.768 kHz crystal, Adafruit UF2 bootloader, S140 6.1.2 and application offset 0x26000. Use a USB data cable. Check the board documentation and INFO_UF2.TXT. Stop if compatibility is uncertain. Save your previous firmware and settings before flashing.

## 02   INSTALL ON THE PUCK

If your puck already runs 1.9, skip flashing. Setup installs files only.
For an existing Stadia puck, connect its USB serial port in step 1 and select Enter DFU mode in step 2. Unplug other pucks if uncertain.
For a new compatible board, double-tap its reset button. On boards without a button, briefly bridge the pads marked RST and GND twice in quick succession if your board supports double reset. Avoid RAW, B+ and VCC.
Copy Stadia-XInput-nRF52840-1.9.uf2 to the new drive containing INFO_UF2.TXT. Wait for the drive to disappear. Reconnect in the wizard after restart. Never copy this UF2 to the controller itself.

## 03   PAIR ONE CONTROLLER

Disconnect the controller from other Bluetooth hosts. Hold Stadia + Y for 2 seconds until orange pulses. The puck scans automatically. Do not pair through Windows. A steady white light indicates a connection. Confirm the wizard shows a connected controller and the input count changes as you move a stick.
To change controllers, switch off the old one, wait for disconnection and choose Find another controller. This clears the saved address. Pair the new one immediately.

BATTERY LEVEL

Install the 1.9 suite and flash the included 1.9 UF2 to the puck. On Windows x64, select “Battery in taskbar (x64, start at sign-in)” during setup. You can also launch Stadia Battery from Start. The number near the clock stays visible when you close the wizard. Check hidden icons if needed. Double-click the battery icon to open the wizard. Right-click and choose Open configuration for the same action. The menu also lets you change startup or exit.

The puck normally reads the battery every 30 seconds. Green starts at 20%, orange covers 10–19%, red means below 10%. At 100% the app shows Full. A dash means no confirmed reading. The puck checks the first reading and changes over five percentage points twice. For an unexpected value, connect in the wizard and select Battery details → Read again. Compare the last Bluetooth reading with any recent notification. If the latest notification and reading differ by more than five points, the display waits for agreement or for the notification to expire. Repeated readings of 10% remain 10%.

USB power and charging are separate. The wizard and Stadia Battery tooltip show USB power connected, absent or unknown from the controller’s Bluetooth Battery Level Status, when supported. The puck cannot measure the controller’s USB voltage. A cable can supply power even with a full battery. If no charging state is reported, two rises can still trigger the estimate unless the controller explicitly reports no wired power.

For connection drops, close the wizard, open Stadia Diagnostics from Start and save a CSV before unplugging the puck. Version 1.9 keeps direct input handling, recovery of USB transfers and rumble retries. The optional log records USB power as 0 unknown, 1 present or 2 absent.

Connect wirelessly first, then attach a USB-C wall charger. Check the wizard or hover over the tray icon. A direct Bluetooth charging status takes priority. Otherwise, two increases within ten minutes without a drop show “Probably charging”. Equal readings are fine. This estimate clears on a decrease, disconnect, stale data or ten minutes without another rise. Unknown does not rule out charging. If stuck at 10%, compare the two values under Battery details before and after charging and reconnecting.

## 04   BUTTON MAPPER

Step 04 lets you change the centre Stadia button. Choose Xbox Guide (default), Steam, Xbox Game Bar (Win + G), Windows, Screenshot, a keyboard key or Disabled. Only Guide sends the Xbox Guide signal. Steam requires Steam installed and Stadia Battery running on Windows x64. Start the taskbar app from Start or enable it at sign-in. These choices affect Windows input only. The controller handles pairing and power itself.

In step 04 Buttons, assign Capture and Assistant independently. Each supports Screenshot, the Windows key, a single USB keyboard key or Disabled. Choose Save to puck. Defaults restores the original selections in the wizard. Save again to keep them. Windows applies its keyboard layout. Vendor-specific Fn keys are outside the standard and some special keys need software support.

## 05   PLAY

Press A in Test and select the responding gamepad. Verify both sticks, buttons and vibration. Alternatively use Win + R, joy.cpl, Properties. Seeing an Xbox device alone does not confirm the Bluetooth link. Vibration requires browser and driver support. By default, Capture sends Win + Print Screen. Assistant sends the Windows key. Stadia sends Guide. Close the wizard before playing.

## TROUBLESHOOTING

No serial port? Use a data cable, close other serial tools and try Edge or Chrome. A blank board has no Stadia port until flashed. For advanced diagnostics use 115200 baud and a newline after STATUS, PAIR (when disconnected) or DFU. Close the wizard before using a terminal.
Uninstall via Windows Settings > Apps. Uninstalling leaves the puck firmware intact.


## 06   CONNECTION HEALTH

Connection Health uses the puck's RAM. Open step 06 after connecting in the wizard. Check RSSI in dBm (closer to zero is stronger), the negotiated BLE interval, timeout, transmitter setting, uptime, report gaps, disconnect reason and USB and rumble errors. A gap can also mean the controller was idle. USB Sleep disconnects are counted separately. The memory figures show heap headroom and the lowest remaining stack space for the main, USB and BLE worker tasks. The watchdog reacts to a stalled request or sustained USB errors, never to lack of movement alone.

### Measuring latency in 1.9

Connect the puck, open step 06 and reset the counters. Move both sticks for 30 seconds. Repeat with vibration. Compare the mean and peak in microseconds (1,000 µs = 1 ms). USB submission measures from the Bluetooth input callback until the puck offers the report to USB. USB completion measures from that same start until the USB transfer completes in the device driver. Do not add these two numbers. Neither includes the controller scan, wireless transit, Windows processing, game or display. Only successful fresh reports count. Superseded reports were replaced by newer input before submission. These are not necessarily lost radio packets. Screenshots use simulated data.

The high-priority USB task wakes on input and pending transfers. The USB input endpoint retains its 1 ms polling interval. The requested BLE interval is 7.5 ms. Check the actual interval in step 06. Battery checks can wait up to three additional seconds during activity. Rumble stop requests have priority over routine battery checks. Neither 1 ms total latency nor a specific performance gain is guaranteed.

The puck requests +4 dBm and a 4-second supervision timeout with a 7.5 ms interval. A longer timeout can delay detection of a genuine disconnect. The USB Sleep feature disconnects Bluetooth after 10 seconds without an active USB host. Scanning restarts when USB returns. Wake the controller if needed.

In 1.9, the chart retains 120 samples across reconnects. A grey marker indicates a gap. Reset counters clears measurements without changing the pairing or button assignments. Active input rate uses intervals of 1–50 ms. Jitter is the average absolute difference between consecutive active intervals. Gaps of 51–250 ms are counted separately and do not prove packet loss.

The puck retries USB transfers before a USB restart. A stuck Bluetooth operation can cause a disconnect after 2.5 seconds and a puck restart if still blocked after 10 seconds with no link. Adaptive radio is optional and resets on power loss. It switches between 0 and +4 dBm. Leave it off for fixed +4 dBm.

Right-click Stadia Battery for Connection Health, reconnect, a vibration test and optional 15% and 5% alerts. The test yields to game rumble. Play time is an estimate after at least five minutes and a three-point drop. Continuous detected charging for three hours shows a reminder. Use Buttons to export or import the three assignments. Check the preview and save to the puck.

No automatic log files. The puck keeps the last 120 signal samples in RAM. The optional Stadia Diagnostics tool retains at most 600 rows in memory. Save a snapshot or a CSV only when needed. Power loss resets the puck's counters. In a snapshot, 127 means unavailable for RSSI or transmit power if shown. Interval units are 1.25 ms and timeout units are 10 ms.
