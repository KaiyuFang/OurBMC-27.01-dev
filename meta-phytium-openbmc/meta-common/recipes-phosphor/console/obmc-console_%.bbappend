FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append:aspeed = " file://server.ttyS0.conf"
SRC_URI:append:pe2201 = " file://server.ttyAMA1.conf \
                          file://80-obmc-console-ttyAMA1-uart.rules \
"

OBMC_CONSOLE_TTYS:aspeed = "ttyS0"
OBMC_CONSOLE_TTYS:pe2201 = "ttyAMA1"

SRC_URI:append = " file://client.2200.conf"
SYSTEMD_SERVICE:${PN} = " obmc-console-ssh@2200.service"

PACKAGECONFIG:append = " concurrent-servers"

do_install:append() {
        install -m 0644 ${UNPACKDIR}/client.2200.conf ${D}${sysconfdir}/${BPN}
}

do_install:append:pe2201() {
    install -d ${D}${sysconfdir}/udev/rules.d
    install -m 0644 ${UNPACKDIR}/80-obmc-console-ttyAMA1-uart.rules ${D}${sysconfdir}/udev/rules.d/
}

FILES_${PN} += "${sysconfdir}/udev/rules.d/80-obmc-console-ttyAMA1-uart.rules"
