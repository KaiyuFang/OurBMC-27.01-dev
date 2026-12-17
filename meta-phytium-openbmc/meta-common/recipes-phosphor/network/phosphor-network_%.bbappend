FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

DEFAULT_NETWORK ?= "00-bmc-eth0.network"

PACKAGECONFIG:remove = "default-link-local-autoconf"

SRC_URI += " \
             file://${DEFAULT_NETWORK} \
"

do_install:append() {
    install -d ${D}/etc/systemd/network/
    install -m 644 ${UNPACKDIR}/*.network ${D}/etc/systemd/network/
}
