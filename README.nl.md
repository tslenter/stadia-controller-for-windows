**[English](README.md)** · Nederlands

# Stadia Controller for Windows

Speel draadloos met je Stadia-controller en een eigen USB-puck. De puck stuurt Xbox 360-invoer rechtstreeks naar Windows. Je kunt de wizard sluiten voordat je speelt.

> [!IMPORTANT]
> **Je Stadia-controller moet de Bluetooth-firmware van Google al hebben.**
> De oorspronkelijke wifi-modus is niet geschikt. De UF2 werkt alleen de puck bij. [Google · Bluetooth](https://support.google.com/stadia/answer/13067284?hl=nl)

[![Windows-installer](docs/setup-nl.svg)](https://github.com/tslenter/stadia-controller-for-windows/releases/download/v1.9/StadiaController-Windows-Setup-1.9.exe) [![UF2](docs/uf2-nl.svg)](https://github.com/tslenter/stadia-controller-for-windows/releases/download/v1.9/Stadia-XInput-nRF52840-1.9.uf2)

**1.9** · Windows 10 / 11 · Offline installer inclusief UF2 · [Handleiding](docs/Handleiding.md) · [SHA-256](downloads/SHA256SUMS)

De installer is niet ondertekend. De wizard gebruikt Edge of Chrome. Je hebt geen Steam-client of Bluetooth-adapter in de pc nodig.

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

![Verbindingsstatus met gesimuleerde meetgegevens](docs/health-nl.png)

## Batterijpercentage · 1.9

Installeer de suite en flash de meegeleverde UF2 van versie 1.9 op de puck. Vink op Windows x64 tijdens de installatie “Batterij in taakbalk (x64, bij aanmelden)” aan. Je kunt Stadia Battery ook vanuit Start openen. Het getal bij de klok blijft zichtbaar als je de wizard sluit. Kijk eventueel bij de verborgen pictogrammen. Dubbelklik op het batterijpictogram om de wizard te openen. Je kunt ook rechtsklikken en Configuratie openen kiezen. Via dit menu wijzig je ook het automatisch starten of sluit je de app af.

De puck leest de batterij normaal elke 30 seconden uit. Vanaf 20% is het pictogram groen, bij 10–19% oranje en onder 10% rood. Bij 100% verschijnt Vol. Een streepje betekent dat er geen bevestigde meting is. De puck controleert de eerste meting en veranderingen van meer dan vijf procentpunten twee keer. Klopt het getal niet? Verbind de puck in de wizard en kies Batterijgegevens → Opnieuw meten. Vergelijk de laatste Bluetooth-meting met een eventuele recente melding. Bij een verschil van meer dan vijf punten tussen de recente melding en meting verdwijnt het getal totdat ze overeenkomen of de melding verloopt. Herhaalde metingen van 10% blijven 10%.

De wizard en de tekst bij het taakbalkpictogram tonen USB-voeding en laadstatus apart. De puck leest via Bluetooth of de controller externe voeding meldt. De puck kan de spanning op de USB-poort van de controller niet zelf meten. Ook een volle accu kan aangesloten zijn. Ontbreekt de laadstatus, dan blijft de schatting op basis van twee stijgingen actief, behalve als de controller expliciet meldt dat er geen USB-voeding is.

Sluit bij haperingen de wizard en open Stadia Diagnostics via Start. Sla het CSV-bestand op voordat je de puck loskoppelt. Versie 1.9 behoudt de directe invoerverwerking en herhaalt mislukte USB- en rumbleoverdrachten. In de kolom usb betekent 0 onbekend, 1 aangesloten en 2 afwezig.

Verbind eerst draadloos en sluit daarna een USB-C-netlader aan. Kijk in de wizard of houd de muis op het taakbalkpictogram. Een directe Bluetooth-laadstatus krijgt voorrang. Ontbreekt die, dan verschijnt na twee stijgingen binnen tien minuten zonder tussentijdse daling “Waarschijnlijk aan het opladen”. Gelijke metingen mogen ertussen zitten. De schatting vervalt bij een daling, verbroken verbinding, verouderde meting of tien minuten zonder stijging. Een onbekende status sluit opladen niet uit. Blijft er 10% staan? Vergelijk de twee waarden onder Batterijgegevens voor en na het opladen en opnieuw verbinden.

Voorbeeld met gesimuleerde gegevens.

![Offline wizard](docs/setup-nl.png)

## Aan de slag

1. Installeer de suite. Sluit een aparte nRF52840 Pro Micro aan met een USB-datakabel.
2. Volg de stap Firmware. Kopieer de UF2 één keer naar het bootloaderstation. Sla dit over als de puck al 1.9 heeft.
3. Houd **Stadia + Y** twee seconden vast totdat het lampje oranje pulseert. De puck koppelt automatisch. Beweeg een stick en controleer de teller.
4. Test in de wizard of druk op **Win + R** en voer `joy.cpl` uit.

| Knop | Standaard |
| --- | --- |
| Stadia | Xbox Guide |
| Vierkant | Win + Print Screen |
| Vier bolletjes | Windows-toets |
| Sticks, triggers, D-pad en actieknoppen | Xbox 360 XInput |

## Knoppen toewijzen

Kies in stap 04 voor de middelste Stadia-knop Xbox Guide (standaard), Steam, Xbox Game Bar (Win + G), Windows, screenshot, een toetsenbordtoets of Uit. Alleen Xbox Guide stuurt het Guide-signaal. Voor Steam moet Steam geïnstalleerd zijn en moet Stadia Battery draaien op Windows x64. Start de taakbalkapp via Start of laat deze bij aanmelden starten. De controller regelt koppelen en aan- of uitzetten zelf.

Kies in stap 04 Knoppen een functie voor het vierkant en de vier bolletjes. Beide kunnen een screenshot maken, de Windows-toets bedienen, een afzonderlijke USB-toets sturen of uitstaan. Kies Opslaan op puck. Standaard zet de keuzes terug in de wizard. Sla daarna opnieuw op. De software volgt de Windows-toetsenbordindeling. Fabrikantspecifieke Fn-toetsen vallen buiten de standaard en sommige speciale toetsen werken alleen met geschikte software.

![Knoppen toewijzen](docs/buttons-nl.png)

## De USB-puck

<img src="docs/puck.webp" width="240" alt="nRF52840 Pro Micro">

nRF52840 Pro Micro · 32.768 kHz · Adafruit UF2 · S140 6.1.2 · `0x26000`

Eén controller per puck. Flashen vervangt de bestaande firmware. Controleer eerst of het bord geschikt is. Eerdere versies zijn op hardware getest. Versie 1.9 is gebouwd en met simulaties getest. Controleer rumble, opnieuw verbinden en USB Sleep op je eigen opstelling.

[3D behuizing · MakerWorld](https://makerworld.com/nl/models/3561024-openpuck-dongle-case-slide-in-sled-magnets#profileId-4075187) · [Build](BUILD.md) · [AGPL-3.0](LICENSE)

Onafhankelijk project op basis van [OpenPuck](https://github.com/safijari/openpuck) · [Stadia HID](https://github.com/larsenglund/stadia-s3-bridge/blob/main/docs/stadia-hid.md) · [GP2040-CE · MIT](Stadia/xinput_descriptors.h)
