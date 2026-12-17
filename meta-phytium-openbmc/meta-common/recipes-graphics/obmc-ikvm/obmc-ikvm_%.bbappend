FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append:pe2201 = " \
                          file://0001-rebase-0001-Phytium-virtual-USB.patch \
                          file://obmc-ikvm.service \
                          file://create_usbhid.sh \
"

RDEPENDS:${PN} += "bash"

do_install:append:pe2201() {
    install -m 0644 ${UNPACKDIR}/obmc-ikvm.service ${D}${systemd_system_unitdir}
    install -m 0755 ${UNPACKDIR}/create_usbhid.sh ${D}${bindir}
}
