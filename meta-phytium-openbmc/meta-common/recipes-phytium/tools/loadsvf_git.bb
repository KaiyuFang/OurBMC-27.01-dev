DESCRIPTION = "CPLD/FPGA Programmer"
PR = "r1"

LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://COPYING;md5=b234ee4d69f5fce4486a80fdaf4a4263"

SRC_URI = "git://github.com/Nuvoton-Israel/loadsvf.git;branch=master;protocol=https \
           file://0001-jtag-Updated-CPLD-with-jtagm-that-supports-Phytium.patch \
           "
SRCREV = "535bfe23c3372fce6cfd40df42d1dc281f826c75"

inherit autotools pkgconfig

DEPENDS += "autoconf-archive-native"

