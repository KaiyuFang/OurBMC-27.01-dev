FILESEXTRAPATHS:prepend := "${THISDIR}/dm-verity:"

RDEPENDS:${PN} += "cryptsetup"

SRC_URI:append = " file://dmverity"

FILES:${PN} += " /dmverity"

do_install:append() {
    install -d ${D}/
    install -m 0755 ${UNPACKDIR}/dmverity ${D}/dmverity
}
