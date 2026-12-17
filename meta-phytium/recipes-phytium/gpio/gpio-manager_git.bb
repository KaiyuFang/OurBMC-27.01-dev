LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://LICENSE;md5=86d3f3a95c324c9479bd8986968f4327"

SRC_URI = "git://gitee.com/openbmc_source/gpio-manager.git;protocol=https;branch=master"
SRC_URI += "file://gpio_defs.json \
           file://0001-gpio-manager-drop-WantedBy-from-template.patch \
           "

SRCREV = "18290f08d79998bdfaa086fcecf3bb5b3195af01"

PV = "1.0+git${SRCPV}"

inherit meson systemd pkgconfig
inherit obmc-phosphor-dbus-service
inherit obmc-phosphor-systemd

EXTRA_OEMESON = "-Dcpp_std=c++23"

DEPENDS += "\
        sdbusplus \
        libgpiod \
        nlohmann-json \
        "
RDEPENDS:${PN} += "bash"

SYSTEMD_SERVICE:${PN} += "gpio-manager@.service gpio-manager@0.service"
SYSTEMD_LINK:${PN} += "gpio-manager@.service:gpio-manager@0.service"

do_install:append() {
    install -d ${D}/etc/default/obmc/gpio
    install -m 0644 ${UNPACKDIR}/gpio_defs.json ${D}/etc/default/obmc/gpio
}
FILES:${PN} += "/etc/default/obmc/gpio/gpio_defs.json"
