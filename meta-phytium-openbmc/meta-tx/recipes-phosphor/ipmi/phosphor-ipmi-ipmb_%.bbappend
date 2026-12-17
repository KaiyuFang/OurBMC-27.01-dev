FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}/${MACHINE}:"

SRC_URI:append = " file://ipmb-channels.json"

do_install:append() {
    install -d ${D}/usr/share/ipmbbridge
    install -m 0644 ${UNPACKDIR}/ipmb-channels.json ${D}/usr/share/ipmbbridge
}
