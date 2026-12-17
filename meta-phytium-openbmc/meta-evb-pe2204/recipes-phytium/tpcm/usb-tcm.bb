SUMMARY = "USB TCM helper and service"
DESCRIPTION = "Installs a small user-space helper and systemd service \
to manage USB-connected TCM devices. The package compiles the \
tcm_user utility from source and installs the usb_tcm.sh helper \
script and a usb-tcm.service unit to start and manage the helper \
on boot."

LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

inherit systemd obmc-phosphor-systemd

RDEPENDS:${PN} += "bash"

SRC_URI += "file://usb_tcm.sh \
            file://tcm_user \
"
S = "${UNPACKDIR}/tcm_user"

SYSTEMD_SERVICE:${PN} = "usb-tcm.service"

do_compile() {
    ${CC} ${CFLAGS} ${LDFLAGS} -o tcm_user tcm_user.c
}

do_install() {
    install -d ${D}/${bindir}
    install -m 0755 ${UNPACKDIR}/usb_tcm.sh ${D}/${bindir}
    install -m 0755 ${S}/tcm_user ${D}/${bindir}
}

FILES:${PN} += "${bindir}/*"
