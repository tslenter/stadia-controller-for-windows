# Build 1.1

Use Bash with Python 3, Arduino CLI and the Adafruit nRF52 core 1.7.0 (including its compatible adafruit-nrfutil). Install NSIS 3 with Modern UI 2 for the Windows installer. Run the following in the project root.

Gebruik Bash met Python 3, Arduino CLI en Adafruit nRF52 core 1.7.0 met bijpassende adafruit-nrfutil. Installeer NSIS 3 met Modern UI 2 voor de installer. Voer dit uit in de projectmap.

```sh
set -e
g++ -std=c++17 stadia-test.cpp -o stadia-bin-test && ./stadia-bin-test
g++ -std=c++17 testkeys.cpp -o stadia-key-test && ./stadia-key-test
g++ -std=c++17 battery-test.cpp -o battery-check && ./battery-check
bash build.sh
cp stadia-bin/Stadia.ino.uf2 downloads/Stadia-XInput-nRF52840-1.1.uf2
makensis Windows/Setup.nsi
(cd downloads && sha256sum *.exe *.uf2 > SHA256SUMS)
```

The Feather target provides the nRF52840 core and S140 6.1.1 layout. Verify the board and bootloader before use. The installer copies the bundled firmware without flashing it.

Het Feather-doel levert de nRF52840-core en S140 6.1.1-indeling. Controleer bord en bootloader voor gebruik. De installer kopieert de firmware zonder te flashen.
