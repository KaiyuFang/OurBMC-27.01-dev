LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://LICENSE;md5=86d3f3a95c324c9479bd8986968f4327"

SRC_URI = "git://gitee.com/tangyi2628/device-manager.git;protocol=https;branch=master \
           file://0001-sdbusplus-match-rename.patch \
           "
SRCREV = "3b1a19305b6f898b61bdae41e848a0270ae44b16"

PV = "1.0+git${SRCPV}"


inherit meson systemd pkgconfig

DEPENDS += "sdbusplus"
DEPENDS += "nlohmann-json"
DEPENDS += "phosphor-logging"
DEPENDS += "phosphor-dbus-interfaces"
DEPENDS += "boost"
DEPENDS += "pciutils"
RDEPENDS:${PN} += "pciutils pciutils-ids"

SYSTEMD_SERVICE:${PN} = "devicemanager.service"

EXTRA_OEMESON = "-Dcpp_std=c++23"
