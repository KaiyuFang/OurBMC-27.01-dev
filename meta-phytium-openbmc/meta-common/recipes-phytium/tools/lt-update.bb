SUMMARY = "LT1703 I2C Firmware Update Utility"
DESCRIPTION = "Standalone I2C flash programming utility for LT1703"
LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://LICENSE;md5=9ebb966ebcf92847f0299b7de607efc3"
PR = "r1"

inherit pkgconfig meson

SRC_URI = "file://${BPN}.tar.xz;protocol=file;version=latest"

PV = "1.0.0"
S = "${UNPACKDIR}/${BPN}"

FILES:${PN} = " \
    ${bindir} \
"
