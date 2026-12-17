PACKAGECONFIG = "veritysetup openssl"

PACKAGECONFIG:remove = "udev"

PACKAGECONFIG:class-native = " \
    veritysetup \
    openssl \
"

do_install:append:class-target() {
    rm -f ${D}${sbindir}/cryptsetup ${D}${sbindir}/integritysetup
    rm -f ${D}${bindir}/cryptsetup ${D}${bindir}/integritysetup
    rm -rf ${D}${includedir}
    rm -rf ${D}${datadir}/man
    rm -rf ${D}${libdir}/pkgconfig
    rm -f ${D}${libdir}/libcryptsetup.so
    find ${D} -name "\.debug" -type d -exec rm -rf {} + 2>/dev/null || true
}

FILES:${PN} = "${sbindir}/veritysetup ${libdir}/libcryptsetup.so*"
FILES:${PN}-doc = ""

INHIBIT_PACKAGE_DEBUG_SPLIT = "1"

RDEPENDS:${PN}:class-target = " \
    libdevmapper \
    libcrypto \
    popt \
    json-c \
    util-linux-libuuid \
"

RDEPENDS:${PN}:class-native = ""

RRECOMMENDS:${PN} = ""
PACKAGES = "${PN}"
