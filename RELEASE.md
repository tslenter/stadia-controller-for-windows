## Stadia Controller for Windows 1.3

**Requires a Stadia Controller with Google's Bluetooth firmware already installed.**
Choose the Windows installer for offline setup in English or Dutch. The UF2 is included. Only flash a compatible nRF52840 Pro Micro. The installer is unsigned.

**Een Stadia-controller met de Bluetooth-firmware van Google is vereist.**
De Windows-installer bevat de offline wizard, handleidingen en UF2. Flash alleen een compatibele nRF52840 Pro Micro. De installer is niet ondertekend.

## Button mapper

Step 04 lets you change the centre Stadia button. Choose Xbox Guide (default), Steam, Xbox Game Bar (Win + G), Windows, Screenshot, a keyboard key or Disabled. Only Guide sends the Xbox Guide signal. Steam requires Steam installed and Stadia Battery running on Windows x64. Start the taskbar app from Start or enable it at sign-in. These choices affect Windows input only. The controller handles pairing and power itself.

In step 04 Buttons, assign Capture and Assistant independently. Each supports Screenshot, the Windows key, a single USB keyboard key or Disabled. Choose Save to puck. Defaults restores the original selections in the wizard. Save again to keep them. Windows applies its keyboard layout. Vendor-specific Fn keys are outside the standard and some special keys need software support.

## Knoppen toewijzen

Kies in stap 04 voor de middelste Stadia-knop Xbox Guide (standaard), Steam, Xbox Game Bar (Win + G), Windows, screenshot, een toetsenbordtoets of Uit. Alleen Xbox Guide stuurt het Guide-signaal. Voor Steam moet Steam geïnstalleerd zijn en moet Stadia Battery draaien op Windows x64. Start de taakbalkapp via Start of laat deze bij aanmelden starten. De controller regelt koppelen en aan- of uitzetten zelf.

Kies in stap 04 Knoppen een functie voor het vierkant en de vier bolletjes. Beide kunnen een screenshot maken, de Windows-toets bedienen, een afzonderlijke USB-toets sturen of uitstaan. Kies Opslaan op puck. Standaard zet de keuzes terug in de wizard. Sla daarna opnieuw op. De software volgt de Windows-toetsenbordindeling. Fabrikantspecifieke Fn-toetsen vallen buiten de standaard en sommige speciale toetsen werken alleen met geschikte software.

## Battery level

Install the 1.3 suite and flash the included 1.3 UF2 to the puck. On Windows x64, select “Battery in taskbar (x64, start at sign-in)” during setup. You can also launch Stadia Battery from Start. The number near the clock stays visible when you close the wizard. Check hidden icons if needed. Click the icon to change startup or exit.

The puck normally reads the battery every 30 seconds. Red means 20% or less. A dash means no confirmed reading. The puck checks the first reading and changes over five percentage points twice. For an unexpected value, connect in the wizard and select Battery details → Read again. Compare the last Bluetooth reading with any recent notification. If the latest notification and reading differ by more than five points, the display waits for agreement or for the notification to expire. Repeated readings of 10% remain 10%.

Connect wirelessly first, then attach a USB-C wall charger. Check the wizard or hover over the tray icon. Charging status requires a readable Bluetooth Battery Level Status characteristic. Unknown means the puck cannot verify charging. If stuck at 10%, compare the two values under Battery details before and after charging and reconnecting.

Rumble, shortcuts and reconnection have been confirmed on physical hardware. The new battery display has been tested with simulated readings.

## Batterijpercentage

Installeer de suite en flash de meegeleverde UF2 van versie 1.3 op de puck. Vink op Windows x64 tijdens de installatie “Batterij in taakbalk (x64, bij aanmelden)” aan. Je kunt Stadia Battery ook vanuit Start openen. Het getal bij de klok blijft zichtbaar als je de wizard sluit. Kijk eventueel bij de verborgen pictogrammen. Klik op het pictogram om automatisch starten te wijzigen of de app af te sluiten.

De puck leest de batterij normaal elke 30 seconden uit. Rood betekent 20% of minder. Een streepje betekent dat er geen bevestigde meting is. De puck controleert de eerste meting en veranderingen van meer dan vijf procentpunten twee keer. Klopt het getal niet? Verbind de puck in de wizard en kies Batterijgegevens → Opnieuw meten. Vergelijk de laatste Bluetooth-meting met een eventuele recente melding. Bij een verschil van meer dan vijf punten tussen de recente melding en meting verdwijnt het getal totdat ze overeenkomen of de melding verloopt. Herhaalde metingen van 10% blijven 10%.

Verbind eerst draadloos en sluit daarna een USB-C-netlader aan. Kijk in de wizard of houd de muis op het taakbalkpictogram. De laadstatus vereist een uitleesbare Bluetooth-functie Battery Level Status. Bij een onbekende laadstatus kan de puck niet vaststellen of de controller oplaadt. Blijft er 10% staan? Vergelijk de twee waarden onder Batterijgegevens voor en na het opladen en opnieuw verbinden.

De werking van rumble, de sneltoetsen en het opnieuw verbinden is bevestigd op de fysieke opstelling. De nieuwe batterijweergave is getest met gesimuleerde waarden.
