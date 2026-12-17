FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append:pe2201 = " file://server.ttyAMA2.conf"

OBMC_CONSOLE_TTYS:pe2201 = "ttyAMA2"
