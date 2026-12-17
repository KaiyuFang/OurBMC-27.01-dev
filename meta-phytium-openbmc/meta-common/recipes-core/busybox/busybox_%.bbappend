FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

PACKAGECONFIG[ifconfig] = ""

SRC_URI += "${@bb.utils.contains('PACKAGECONFIG', 'ifconfig', 'file://ifconfig.cfg', '', d)}"
