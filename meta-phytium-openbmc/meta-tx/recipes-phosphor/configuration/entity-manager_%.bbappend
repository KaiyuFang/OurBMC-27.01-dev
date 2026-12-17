FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}/${MACHINE}:"

SRC_URI += "\
            file://blacklist.json \
            file://whiteListBin.json \
            file://baseboard.fru.bin \
            file://ps23.fru.bin \
"

do_install:append() {
    install -d ${D}${datadir}/entity-manager
    install -m 0444 ${UNPACKDIR}/whiteListBin.json ${D}${datadir}/entity-manager

    install -d ${D}/etc/fru
    install -m 0644 ${UNPACKDIR}/*fru.bin ${D}/etc/fru

    install -d ${D}${datadir}/entity-manager
    install -m 0644 ${UNPACKDIR}/blacklist.json ${D}${datadir}/entity-manager
}

FILES:${PN} += "/etc/fru"
