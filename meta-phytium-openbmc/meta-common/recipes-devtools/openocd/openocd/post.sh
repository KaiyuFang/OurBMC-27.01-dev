#!/bin/bash

# If external debugger need to be used, run this script to avoid conflict

# Set GPIO 1_8, 1_9, 4_14, 4_15, 5_1 to input mode
gpiochip1_drc="0x28035004"
gpiochip4_drc="0x28038004"
gpiochip5_drc="0x28039004"

#GPIO1_8 & GPIO1_9: bits [9:8], set to 00
drc_val1=$(($(devmem $gpiochip1_drc 32) & 0xFFFFFCFF))
devmem $gpiochip1_drc 32 $drc_val1

#GPIO4_14 & GPIO4_15: bits [15:14], set to 00
drc_val4=$(($(devmem $gpiochip4_drc 32) & 0xFFFF3FFF))
devmem $gpiochip4_drc 32 $drc_val4

#GPIO5_1: bit [1], set to 0
drc_val5=$(($(devmem $gpiochip5_drc 32) & 0xFFFFFFFD))
devmem $gpiochip5_drc 32 $drc_val5
