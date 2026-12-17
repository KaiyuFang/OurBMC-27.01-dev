FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI += "\
            file://blacklist.json \
            file://whiteListBin.json \
            file://tss.fru.bin \
            file://baseboard.fru.bin \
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
