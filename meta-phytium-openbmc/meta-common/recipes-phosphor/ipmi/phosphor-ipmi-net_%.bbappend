FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI += "file://0001-applied-0001-ipmi-audit-record.patch"

ALT_RMCPP_IFACE = "eth1"

SYSTEMD_SERVICE:${PN} += "\
    ${PN}@${ALT_RMCPP_IFACE}.service \
    ${PN}@${ALT_RMCPP_IFACE}.socket \
    "
