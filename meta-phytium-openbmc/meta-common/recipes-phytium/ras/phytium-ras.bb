SUMMARY = "The libcper for the phytium"
LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"
PV = "1.0"
PR = "r0"

inherit pkgconfig meson
inherit obmc-phosphor-systemd

SYSTEMD_SERVICE:${PN} += "phytium-ras-monitor.service"

SRC_URI = "file://phytium-ras;protocol=file;version=latest"
S = "${UNPACKDIR}/${BPN}"

DEPENDS += " \
    sdbusplus \
    boost \
    fmt \
    phosphor-dbus-interfaces \
    phosphor-logging \
    libcper \
    libcereal \
    "

CXXFLAGS:append = " -std=c++23"

ALLOW_EMPTY:${PN} = "1"
