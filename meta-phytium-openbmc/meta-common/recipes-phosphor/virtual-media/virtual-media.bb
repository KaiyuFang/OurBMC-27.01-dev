SUMMARY = "Virtual Media Service"
DESCRIPTION = "Virtual Media Service"

SRC_URI = "git://gitee.com/openbmc_source/virtual-media.git;protocol=https;branch=master \
           file://virtual-media.json \
           file://0001-boost-1.92-process-v1-headers.patch \
           "
SRCREV = "aeff19745405020dd5204fd4ab61f6d96fec7519"

PV = "1.0+git${SRCPV}"

LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://${S}/LICENSE;md5=e3fc50a88d0a364313df4b21ef20c29e"

SYSTEMD_SERVICE:${PN} += "xyz.openbmc_project.VirtualMedia.service"

DEPENDS = "udev nlohmann-json systemd sdbusplus boost"

RDEPENDS:${PN} += "nbd-client nbdkit cifs-utils"

inherit meson pkgconfig systemd

EXTRA_OEMESON:append = " -Dlegacy-mode=enabled -Dtests=disabled"

FULL_OPTIMIZATION = "-Os -pipe -flto"

do_install:append() {
    install -m 0644 ${UNPACKDIR}/virtual-media.json ${D}${sysconfdir}
}
