LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://LICENSE;md5=86d3f3a95c324c9479bd8986968f4327"

SRC_URI = "git://gitee.com/openbmc_source/power-limit.git;protocol=https;branch=master"
# Note:
#    Please configure according to the actual hardware environment, and
# this is only a reference software. Please use your own solution.
SRC_URI:append = " file://power-limit.json \
           file://0001-sdbusplus-match-rename.patch \
           "
SRCREV = "f7925fdb7adb9ac8ffe1b14022c3923fd8cd082b"

PV = "1.0+git${SRCPV}"


inherit meson systemd pkgconfig
inherit obmc-phosphor-dbus-service
inherit obmc-phosphor-systemd

DEPENDS += "sdbusplus"
DEPENDS += "nlohmann-json"
DEPENDS += "boost"

EXTRA_OEMESON = "-Dcpp_std=c++23"

SYSTEMD_SERVICE:${PN} = "powermanager.service"

FILES:${PN} = " \
                ${systemd_system_unitdir} \
                ${bindir}/powermanager \
                ${datadir}/powermanager \
"

do_install:append() {
    install -d ${D}${datadir}/powermanager
    install -m 0644 ${UNPACKDIR}/power-limit.json ${D}${datadir}/powermanager
}
