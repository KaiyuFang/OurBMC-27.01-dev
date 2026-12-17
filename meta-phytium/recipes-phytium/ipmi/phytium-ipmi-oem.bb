SUMMARY = "phytium OEM IPMI commands"
DESCRIPTION = "phytium OEM IPMI commands"

LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://LICENSE;md5=86d3f3a95c324c9479bd8986968f4327"

SRC_URI = "git://gitee.com/ourbmc/phytium-ipmi-oem.git;protocol=https;branch=master"
SRCREV = "fa99ea16bf985640a0382bd26d14eec3d310adb6"

PV = "1.0+git${SRCPV}"


DEPENDS = "boost phosphor-ipmi-host phosphor-logging fmt ipmi-blob-tool"

inherit cmake obmc-phosphor-ipmiprovider-symlink pkgconfig

EXTRA_OECMAKE="-DYOCTO=1"

LIBRARY_NAMES = "libphytiumoemcmds.so"

HOSTIPMI_PROVIDER_LIBRARY += "${LIBRARY_NAMES}"
NETIPMI_PROVIDER_LIBRARY += "${LIBRARY_NAMES}"

FILES:${PN}:append = " ${libdir}/ipmid-providers/lib*${SOLIBS}"
FILES:${PN}:append = " ${libdir}/host-ipmid/lib*${SOLIBS}"
FILES:${PN}:append = " ${libdir}/net-ipmid/lib*${SOLIBS}"
FILES:${PN}-dev:append = " ${libdir}/ipmid-providers/lib*${SOLIBSDEV}"
