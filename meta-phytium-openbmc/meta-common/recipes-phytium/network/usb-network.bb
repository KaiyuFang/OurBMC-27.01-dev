LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://${COREBASE}/meta/files/common-licenses/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

inherit systemd obmc-phosphor-systemd

DEPENDS += "systemd"
RDEPENDS:${PN} += "libsystemd"
RDEPENDS:${PN} += "bash"

SRC_URI += "\
            file://usb_network.sh \
            file://00-bmc-usb0.network \
            file://usb-network.conf \
"

S = "${UNPACKDIR}"

SYSTEMD_SERVICE:${PN} = "usb-network.service"

FILES:${PN} += "\
                ${sysconfdir}/systemd/network/00-bmc-usb0.network \
                ${systemd_system_unitdir} \
"

do_install() {
    install -d ${D}${sbindir}
    install -m 0755 ${UNPACKDIR}/usb_network.sh ${D}${sbindir}

    install -d ${D}${sysconfdir}/systemd/network/
    install -m 0644 ${UNPACKDIR}/00-bmc-usb0.network ${D}${sysconfdir}/systemd/network

    install -d ${D}${sysconfdir}/
    install -m 0644 ${UNPACKDIR}/usb-network.conf ${D}${sysconfdir}
}
