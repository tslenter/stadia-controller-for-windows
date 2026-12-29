## Stadia Controller for Windows 1.9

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

## Connection Health

Connection Health uses the puck's RAM. Open step 06 after connecting in the wizard. Check RSSI in dBm (closer to zero is stronger), the negotiated BLE interval, timeout, transmitter setting, uptime, report gaps, disconnect reason and USB and rumble errors. A gap can also mean the controller was idle. USB Sleep disconnects are counted separately. The memory figures show heap headroom and the lowest remaining stack space for the main, USB and BLE worker tasks. The watchdog reacts to a stalled request or sustained USB errors, never to lack of movement alone.

### Measuring latency in 1.9

Connect the puck, open step 06 and reset the counters. Move both sticks for 30 seconds. Repeat with vibration. Compare the mean and peak in microseconds (1,000 µs = 1 ms). USB submission measures from the Bluetooth input callback until the puck offers the report to USB. USB completion measures from that same start until the USB transfer completes in the device driver. Do not add these two numbers. Neither includes the controller scan, wireless transit, Windows processing, game or display. Only successful fresh reports count. Superseded reports were replaced by newer input before submission. These are not necessarily lost radio packets. Screenshots use simulated data.

The high-priority USB task wakes on input and pending transfers. The USB input endpoint retains its 1 ms polling interval. The requested BLE interval is 7.5 ms. Check the actual interval in step 06. Battery checks can wait up to three additional seconds during activity. Rumble stop requests have priority over routine battery checks. Neither 1 ms total latency nor a specific performance gain is guaranteed.

The puck requests +4 dBm and a 4-second supervision timeout with a 7.5 ms interval. A longer timeout can delay detection of a genuine disconnect. The USB Sleep feature disconnects Bluetooth after 10 seconds without an active USB host. Scanning restarts when USB returns. Wake the controller if needed.

In 1.9, the chart retains 120 samples across reconnects. A grey marker indicates a gap. Reset counters clears measurements without changing the pairing or button assignments. Active input rate uses intervals of 1–50 ms. Jitter is the average absolute difference between consecutive active intervals. Gaps of 51–250 ms are counted separately and do not prove packet loss.

The puck retries USB transfers before a USB restart. A stuck Bluetooth operation can cause a disconnect after 2.5 seconds and a puck restart if still blocked after 10 seconds with no link. Adaptive radio is optional and resets on power loss. It switches between 0 and +4 dBm. Leave it off for fixed +4 dBm.

Right-click Stadia Battery for Connection Health, reconnect, a vibration test and optional 15% and 5% alerts. The test yields to game rumble. Play time is an estimate after at least five minutes and a three-point drop. Continuous detected charging for three hours shows a reminder. Use Buttons to export or import the three assignments. Check the preview and save to the puck.

No automatic log files. The puck keeps the last 120 signal samples in RAM. The optional Stadia Diagnostics tool retains at most 600 rows in memory. Save a snapshot or a CSV only when needed. Power loss resets the puck's counters. In a snapshot, 127 means unavailable for RSSI or transmit power if shown. Interval units are 1.25 ms and timeout units are 10 ms.

## Battery level

Install the 1.9 suite and flash the included 1.9 UF2 to the puck. On Windows x64, select “Battery in taskbar (x64, start at sign-in)” during setup. You can also launch Stadia Battery from Start. The number near the clock stays visible when you close the wizard. Check hidden icons if needed. Double-click the battery icon to open the wizard. Right-click and choose Open configuration for the same action. The menu also lets you change startup or exit.

The puck normally reads the battery every 30 seconds. Green starts at 20%, orange covers 10–19%, red means below 10%. At 100% the app shows Full. A dash means no confirmed reading. The puck checks the first reading and changes over five percentage points twice. For an unexpected value, connect in the wizard and select Battery details → Read again. Compare the last Bluetooth reading with any recent notification. If the latest notification and reading differ by more than five points, the display waits for agreement or for the notification to expire. Repeated readings of 10% remain 10%.

USB power and charging are separate. The wizard and Stadia Battery tooltip show USB power connected, absent or unknown from the controller’s Bluetooth Battery Level Status, when supported. The puck cannot measure the controller’s USB voltage. A cable can supply power even with a full battery. If no charging state is reported, two rises can still trigger the estimate unless the controller explicitly reports no wired power.

For connection drops, close the wizard, open Stadia Diagnostics from Start and save a CSV before unplugging the puck. Version 1.9 keeps direct input handling, recovery of USB transfers and rumble retries. The optional log records USB power as 0 unknown, 1 present or 2 absent.

Connect wirelessly first, then attach a USB-C wall charger. Check the wizard or hover over the tray icon. A direct Bluetooth charging status takes priority. Otherwise, two increases within ten minutes without a drop show “Probably charging”. Equal readings are fine. This estimate clears on a decrease, disconnect, stale data or ten minutes without another rise. Unknown does not rule out charging. If stuck at 10%, compare the two values under Battery details before and after charging and reconnecting.

Earlier versions were tested on hardware. Version 1.9 has been built and tested with simulated data. Verify rumble, reconnect and USB Sleep on your setup.

## Verbindingsstatus

Open na het verbinden stap 06 Verbinding. Bekijk de signaalsterkte in dBm (dichter bij nul is sterker), het werkelijke BLE-interval, de time-out, het zendvermogen, de bedrijfstijd, invoerpauzes, de reden van de laatste verbreking en USB- en rumblefouten. Een pauze kan ook ontstaan als je niets beweegt. USB Sleep heeft een aparte teller. Het geheugenoverzicht toont de resterende heapruimte en de kleinste vrije stackruimte van de hoofdtaak, USB-taak en BLE-werktaak. De bewaking grijpt alleen in bij een vastgelopen aanvraag of aanhoudende USB-fouten.

### Vertraging meten in 1.9

Verbind de puck, open stap 06 en wis de tellers. Beweeg beide sticks 30 seconden. Herhaal de proef met trilling. Vergelijk het gemiddelde en de piek in microseconden (1.000 µs = 1 ms). USB-aanbod meet vanaf de ontvangst van de invoer in de Bluetooth-software van de puck totdat de puck het rapport aan USB aanbiedt. USB voltooid meet vanaf hetzelfde beginpunt totdat het USB-stuurprogramma op de puck de overdracht bevestigt. Tel de twee tijden niet bij elkaar op. De metingen sluiten de controller, radiotransmissie, verwerking in Windows, het spel en het scherm uit. Alleen geslaagde overdrachten van nieuwe invoer tellen mee. Vervangen rapporten zijn vóór verzending door nieuwere invoer ingehaald. Dit betekent niet automatisch dat er radiopakketten verloren gingen. De schermafbeeldingen gebruiken gesimuleerde gegevens.

De USB-taak met hoge prioriteit reageert op nieuwe invoer en het vrijkomen van USB bij wachtende invoer. De USB-invoer behoudt het pollinginterval van 1 ms. De puck vraagt een BLE-interval van 7,5 ms aan. Controleer het werkelijke interval in stap 06. Bij activiteit kunnen batterijcontroles tot drie seconden extra wachten. Het stoppen van trilling krijgt voorrang op gewone batterijcontroles. Een totale vertraging van 1 ms of een specifieke prestatiewinst is niet gegarandeerd.

De puck vraagt +4 dBm en een time-out van 4 seconden aan met een interval van 7,5 ms. Een langere time-out kan de herkenning van een echte verbindingsbreuk vertragen. USB Sleep verbreekt Bluetooth na 10 seconden zonder actieve USB-host. Zodra USB terugkomt, zoekt de puck opnieuw naar de controller. Zet de controller zo nodig aan.

In 1.9 blijven 120 metingen bewaard bij opnieuw verbinden. Een grijs streepje markeert een onderbreking. Tellers wissen laat de koppeling en knopinstellingen intact. Actieve invoer gebruikt intervallen van 1–50 ms. Jitter is het gemiddelde absolute verschil tussen opeenvolgende actieve intervallen. Pauzes van 51–250 ms worden apart geteld en bewijzen geen pakketverlies.

Bij USB-fouten probeert de puck eerst herstel zonder USB-herstart. Een vastgelopen Bluetooth-opdracht kan na 2,5 seconden de verbinding verbreken. Als de opdracht na 10 seconden nog vastzit en er geen verbinding meer is, herstart de puck. Automatisch zendvermogen schakelt tussen 0 en +4 dBm. Het staat standaard uit en wordt na stroomverlies gewist. Laat het uit voor vast +4 dBm.

Klik rechts op Stadia Battery voor Verbindingsstatus, opnieuw verbinden, trilling testen en optionele meldingen bij 15% en 5%. Trillingen uit een spel krijgen voorrang. De geschatte speeltijd verschijnt na minimaal vijf minuten en drie procentpunten daling. Na drie uur onafgebroken herkend laden verschijnt een melding. Bij Knoppen kun je de drie toewijzingen exporteren en importeren. Controleer het voorbeeld en sla de keuzes op de puck op.

De software schrijft geen automatische logbestanden. De puck bewaart de laatste 120 signaalmetingen in RAM. De losse tool Stadia Diagnostics bewaart maximaal 600 regels in het werkgeheugen. Alleen met de knop voor opslaan maak je een momentopname of CSV. De tellers verdwijnen als de puck stroom verliest. Het interval in de CSV staat in eenheden van 1,25 ms en de time-out in eenheden van 10 ms.

## Batterijpercentage

Installeer de suite en flash de meegeleverde UF2 van versie 1.9 op de puck. Vink op Windows x64 tijdens de installatie “Batterij in taakbalk (x64, bij aanmelden)” aan. Je kunt Stadia Battery ook vanuit Start openen. Het getal bij de klok blijft zichtbaar als je de wizard sluit. Kijk eventueel bij de verborgen pictogrammen. Dubbelklik op het batterijpictogram om de wizard te openen. Je kunt ook rechtsklikken en Configuratie openen kiezen. Via dit menu wijzig je ook het automatisch starten of sluit je de app af.

De puck leest de batterij normaal elke 30 seconden uit. Vanaf 20% is het pictogram groen, bij 10–19% oranje en onder 10% rood. Bij 100% verschijnt Vol. Een streepje betekent dat er geen bevestigde meting is. De puck controleert de eerste meting en veranderingen van meer dan vijf procentpunten twee keer. Klopt het getal niet? Verbind de puck in de wizard en kies Batterijgegevens → Opnieuw meten. Vergelijk de laatste Bluetooth-meting met een eventuele recente melding. Bij een verschil van meer dan vijf punten tussen de recente melding en meting verdwijnt het getal totdat ze overeenkomen of de melding verloopt. Herhaalde metingen van 10% blijven 10%.

De wizard en de tekst bij het taakbalkpictogram tonen USB-voeding en laadstatus apart. De puck leest via Bluetooth of de controller externe voeding meldt. De puck kan de spanning op de USB-poort van de controller niet zelf meten. Ook een volle accu kan aangesloten zijn. Ontbreekt de laadstatus, dan blijft de schatting op basis van twee stijgingen actief, behalve als de controller expliciet meldt dat er geen USB-voeding is.

Sluit bij haperingen de wizard en open Stadia Diagnostics via Start. Sla het CSV-bestand op voordat je de puck loskoppelt. Versie 1.9 behoudt de directe invoerverwerking en herhaalt mislukte USB- en rumbleoverdrachten. In de kolom usb betekent 0 onbekend, 1 aangesloten en 2 afwezig.

Verbind eerst draadloos en sluit daarna een USB-C-netlader aan. Kijk in de wizard of houd de muis op het taakbalkpictogram. Een directe Bluetooth-laadstatus krijgt voorrang. Ontbreekt die, dan verschijnt na twee stijgingen binnen tien minuten zonder tussentijdse daling “Waarschijnlijk aan het opladen”. Gelijke metingen mogen ertussen zitten. De schatting vervalt bij een daling, verbroken verbinding, verouderde meting of tien minuten zonder stijging. Een onbekende status sluit opladen niet uit. Blijft er 10% staan? Vergelijk de twee waarden onder Batterijgegevens voor en na het opladen en opnieuw verbinden.

Eerdere versies zijn op hardware getest. Versie 1.9 is gebouwd en met simulaties getest. Controleer rumble, opnieuw verbinden en USB Sleep op je eigen opstelling.
