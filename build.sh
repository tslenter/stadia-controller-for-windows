set -e
arduino-cli compile -b adafruit:nrf52:feather52840 --build-path "$PWD/stadia-cache" --output-dir "$PWD/stadia-bin" --build-property 'build.extra_flags=-DNRF52840_XXAA {build.flags.usb} -DCFG_TUD_TASK_QUEUE_SZ=128' --build-property 'compiler.c.elf.extra_flags=-Wl,--wrap=tud_vendor_control_xfer_cb -Wl,--wrap=tud_descriptor_string_cb' Stadia
bash ./gen_uf2.sh stadia-bin/Stadia.ino.hex stadia-bin/Stadia.ino.uf2
