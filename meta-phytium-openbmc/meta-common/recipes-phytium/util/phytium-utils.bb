LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://${COREBASE}/meta/files/common-licenses/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

RDEPENDS:${PN} += "bash"

SRC_URI = " \
           file://last-state-update \
           file://phytium-util \
          "

PV = "1.0.0+local"

S = "${UNPACKDIR}"

inherit obmc-phosphor-systemd

SYSTEMD_SERVICE:${PN} = " \
                         id-button-pressed.service \
                         last-state-update@.service \
                         power-good-event@.service \
                         "

do_install() {
    install -d ${D}${bindir}

    install -m 0755 ${UNPACKDIR}/last-state-update ${D}${bindir}
    install -m 0755 ${UNPACKDIR}/phytium-util ${D}${bindir}
}

FILES:${PN} = "${systemd_system_unitdir} ${bindir}"
