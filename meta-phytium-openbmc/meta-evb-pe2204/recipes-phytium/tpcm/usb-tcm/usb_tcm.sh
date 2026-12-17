#!/bin/bash

cd /sys/kernel/config/usb_gadget

if [ ! -f "usb-tcm" ]; then
    mkdir usb-tcm
    cd usb-tcm

    echo 0x4875 > idVendor  # Linux foundation
    echo 0x0100 > idProduct # Multifunction composite gadget
    mkdir -p strings/0x409
    echo "PE2201 TCM USB TEXT" > strings/0x409/manufacturer
    echo "Phytium usb tcm" > strings/0x409/product

    mkdir -p configs/c.1
    echo 100 > configs/c.1/MaxPower
    mkdir -p configs/c.1/strings/0x409
    echo "g_usb_tcm" > configs/c.1/strings/0x409/configuration

    mkdir -p functions/usb_tcm.usb0

    ln -s functions/usb_tcm.usb0 configs/c.1

    echo "$1" > UDC

fi
exit 0
