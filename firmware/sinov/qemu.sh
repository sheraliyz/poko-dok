#!/bin/bash
# Proshivkani ESP32-S3 emulyatorida yurgizadi: SIM=sim.bin ./qemu.sh PORT NOM
#   127.0.0.1:PORT da pult sahifasi, NOM.sock da UART. Xotira nusxasi NOM.bin da saqlanadi.
#   QEMU: Espressif ning qemu-system-xtensa dasturi (idf_tools.py install qemu-xtensa).
S=$(realpath "${SIM:?SIM ga birlashtirilgan sinov faylini koʻrsating}"); cd "$(dirname "$0")"
[ -f "$2.bin" ] || cp "$S" "$2.bin"; rm -f "$2.sock"
exec "${QEMU:-qemu-system-xtensa}" -M esp32s3 -display none -monitor none -drive "file=$2.bin,if=mtd,format=raw" \
  -global driver=timer.esp32s3.timg,property=wdt_disable,value=true \
  -nic "user,model=open_eth,hostfwd=tcp:127.0.0.1:$1-:80" -serial "${SERIAL:-unix:$2.sock,server=on,wait=off}"
