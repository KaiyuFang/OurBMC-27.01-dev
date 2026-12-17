#!/bin/bash
# PAD setup for MJTAG to GPIO

addrs=(0x32b30154 0x32b30158 0x32b30160 0x32b301F8 0x32b301FC)
for addr in ${addrs[@]}; do
    devmem $addr 32 0x46
done
