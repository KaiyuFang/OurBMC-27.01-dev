FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI += "file://80-net-setup-link.rules"

do_install:append() {
    install -m 0644 ${UNPACKDIR}/80-net-setup-link.rules ${D}/${nonarch_base_libdir}/udev/rules.d
}
