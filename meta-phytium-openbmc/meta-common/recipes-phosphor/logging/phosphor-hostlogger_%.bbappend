FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append:aspeed = " file://ttyS0.conf"
SRC_URI:append:pe2201 = " file://ttyAMA1.conf"

SYSTEMD_SERVICE:${PN}:remove = "hostlogger@.service"

FILES:${PN} += "${systemd_system_unitdir}/*.service"
