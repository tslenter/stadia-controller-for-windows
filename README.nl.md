**[English](README.md)** · Nederlands

# Stadia Controller for Windows

Speel draadloos met je Stadia-controller en een eigen USB-puck. De puck stuurt Xbox 360-invoer rechtstreeks naar Windows. Je kunt de wizard sluiten voordat je speelt.

> [!IMPORTANT]
> **Je Stadia-controller moet de Bluetooth-firmware van Google al hebben.**
> De oorspronkelijke wifi-modus is niet geschikt. De UF2 werkt alleen de puck bij. [Google · Bluetooth](https://support.google.com/stadia/answer/13067284?hl=nl)

[![Windows-installer](docs/setup-nl.svg)](https://github.com/tslenter/stadia-controller-for-windows/releases/download/v1.1/StadiaController-Windows-Setup-1.1.exe) [![UF2](docs/uf2-nl.svg)](https://github.com/tslenter/stadia-controller-for-windows/releases/download/v1.1/Stadia-XInput-nRF52840-1.1.uf2)

**1.1** · Windows 10 / 11 · Offline installer inclusief UF2 · [Handleiding](docs/Handleiding.md) · [SHA-256](downloads/SHA256SUMS)

De installer is niet ondertekend. De wizard gebruikt Edge of Chrome. Je hebt geen Steam-client of Bluetooth-adapter in de pc nodig.

## Batterijpercentage · 1.1

Verbind de puck met de wizard. Het batterijpercentage van de Stadia-controller verschijnt onder de afbeelding op iedere stap. De puck vraagt het niveau elke 30 seconden op en verwerkt ook meldingen van de controller. Bij 20% of minder verschijnt een waarschuwing. Een streepje betekent dat er geen actuele meting is. De indicator werkt in de wizard. Windows ziet een bedrade Xbox-controller.

Voorbeeld met gesimuleerde gegevens.

![Offline wizard](docs/setup-nl.png)

## Aan de slag

1. Installeer de suite. Sluit een aparte nRF52840 Pro Micro aan met een USB-datakabel.
2. Volg de stap Firmware. Kopieer de UF2 één keer naar het bootloaderstation. Sla dit over als de puck al 1.1 heeft.
3. Houd **Stadia + Y** twee seconden vast totdat het lampje oranje pulseert. De puck koppelt automatisch. Beweeg een stick en controleer de teller.
4. Test in de wizard of druk op **Win + R** en voer `joy.cpl` uit.

| Knop | Standaard |
| --- | --- |
| Stadia | Xbox Guide |
| Vierkant | Win + Print Screen |
| Vier bolletjes | Windows-toets |
| Sticks, triggers, D-pad en actieknoppen | Xbox 360 XInput |

## Knoppen toewijzen

Kies in stap 04 Knoppen een functie voor het vierkant en de vier bolletjes. Beide kunnen een screenshot maken, de Windows-toets bedienen, een afzonderlijke USB-toets sturen of uitstaan. Kies Opslaan op puck. Standaard zet de keuzes terug in de wizard. Sla daarna opnieuw op. De software volgt de Windows-toetsenbordindeling. Fabrikantspecifieke Fn-toetsen vallen buiten de standaard en sommige speciale toetsen werken alleen met geschikte software.

![Knoppen toewijzen](docs/buttons-nl.png)

## De USB-puck

<img src="docs/puck.webp" width="240" alt="nRF52840 Pro Micro">

nRF52840 Pro Micro · 32.768 kHz · Adafruit UF2 · S140 6.1.1 · `0x26000`

Eén controller per puck. Flashen vervangt de bestaande firmware. Controleer eerst of het bord geschikt is. De werking van rumble, de sneltoetsen en het opnieuw verbinden is bevestigd op de fysieke opstelling. De nieuwe batterijweergave is getest met gesimuleerde waarden.

[3D behuizing · MakerWorld](https://makerworld.com/nl/models/3561024-openpuck-dongle-case-slide-in-sled-magnets#profileId-4075187) · [Build](BUILD.md) · [AGPL-3.0](LICENSE)

Onafhankelijk project op basis van [OpenPuck](https://github.com/safijari/openpuck) · [Stadia HID](https://github.com/larsenglund/stadia-s3-bridge/blob/main/docs/stadia-hid.md) · [GP2040-CE · MIT](Stadia/xinput_descriptors.h)
