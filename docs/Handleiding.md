# STADIA CONTROLLER FOR WINDOWS   /   1.1
Offline installatie voor Windows 10 en 11 • Edge of Chrome

## 01   CONTROLEER DE HARDWARE

Je hebt een Stadia-controller nodig waarop de Bluetooth-firmware van Google al is geïnstalleerd. De oorspronkelijke wifi-firmware werkt niet met de puck. Dit pakket verandert de firmware van je controller niet.

Gebruik een aparte nRF52840 Pro Micro met 32,768kHz-kristal, Adafruit UF2-bootloader, S140 6.1.1 en applicatiestart 0x26000. Gebruik een USB-datakabel. Controleer de borddocumentatie en INFO_UF2.TXT. Stop bij twijfel. Bewaar je vorige firmware en instellingen voordat je flasht.

## 02   INSTALLEER OP DE PUCK

Heb je al versie 1.1 op de puck? Sla het flashen over. De installer plaatst alleen bestanden op je pc.
Verbind een bestaande Stadia-puck in stap 1 via de seriële USB-poort. Kies in stap 2 DFU-modus starten. Haal bij twijfel andere pucks uit je pc.
Druk op een nieuw compatibel bord twee keer snel op reset. Heeft het bord geen knop en ondersteunt het een dubbele reset? Verbind dan de contacten met de opdruk RST en GND twee keer kort na elkaar. Raak RAW, B+ en VCC niet aan.
Kopieer Stadia-XInput-nRF52840-1.1.uf2 naar het nieuwe station met INFO_UF2.TXT. Wacht tot het station verdwijnt. Verbind de puck na de herstart opnieuw met de wizard. Zet de UF2 nooit op de controller zelf.

## 03   KOPPEL ÉÉN CONTROLLER

Verbreek bestaande Bluetooth-verbindingen met andere apparaten. Houd Stadia + Y twee seconden vast totdat het lampje oranje pulseert. De puck zoekt automatisch. Koppel niet via Windows. Continu wit betekent dat er een verbinding is. Controleer of de wizard een verbonden controller toont en de teller oploopt als je een stick beweegt.
Wisselen? Zet de vorige controller uit, wacht tot de verbinding is verbroken en kies Andere controller zoeken. Het opgeslagen adres wordt gewist. Koppel direct de nieuwe controller.

BATTERIJPERCENTAGE

Verbind de puck met de wizard. Het batterijpercentage van de Stadia-controller verschijnt onder de afbeelding op iedere stap. De puck vraagt het niveau elke 30 seconden op en verwerkt ook meldingen van de controller. Bij 20% of minder verschijnt een waarschuwing. Een streepje betekent dat er geen actuele meting is. De indicator werkt in de wizard. Windows ziet een bedrade Xbox-controller.

## 04   KNOPPEN TOEWIJZEN

Kies in stap 04 Knoppen een functie voor het vierkant en de vier bolletjes. Beide kunnen een screenshot maken, de Windows-toets bedienen, een afzonderlijke USB-toets sturen of uitstaan. Kies Opslaan op puck. Standaard zet de keuzes terug in de wizard. Sla daarna opnieuw op. De software volgt de Windows-toetsenbordindeling. Fabrikantspecifieke Fn-toetsen vallen buiten de standaard en sommige speciale toetsen werken alleen met geschikte software.

## 05   SPELEN

Druk bij Testen op A en kies de gamepad die reageert. Test sticks, knoppen en trilling. Je kunt ook Win + R, joy.cpl en Eigenschappen gebruiken. Alleen een Xbox-apparaat in de lijst bewijst nog geen Bluetooth-verbinding. Voor trilling moeten browser en stuurprogramma dit ondersteunen. Standaard stuurt het vierkant Win + Print Screen. De vier bolletjes sturen de Windows-toets. Stadia stuurt Guide. Sluit de wizard voordat je speelt.

## PROBLEMEN OPLOSSEN

Geen poort? Gebruik een datakabel, sluit andere seriële programma’s en probeer Edge of Chrome. Een nieuw bord krijgt pas een Stadia-poort na het flashen. Voor diagnose kun je op 115200 baud STATUS, PAIR (zonder verbonden controller) of DFU sturen, gevolgd door een nieuwe regel. Sluit eerst de wizard.
Verwijderen kan via Windows-instellingen > Apps. De firmware op de puck blijft staan.
