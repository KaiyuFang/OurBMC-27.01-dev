FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI += "\
    file://0001-applied-0001-snoopd-two-port-mode.patch \
    file://0002-rebase-0002-boot-monitor.patch \
    file://0003-rebase-0003-boot-monitor-microseconds.patch \
"

inherit obmc-phosphor-systemd

EXTRA_OEMESON += "-Duse-two-ports=enabled"

POST_CODE_BYTES = "2"

SNOOP_DEVICE:pe2201 = "phytium-snoop-ctrl"
SNOOP_DEVICE:aspeed = "aspeed-lpc-snoop"

PACKAGECONFIG[monitor] = "-Dmonitor=enabled,-Dmonitor=disabled"
PACKAGECONFIG:append = " monitor"

MONITOR_TMPL = "host-postd-monitor@.service"
SYSTEMD_SERVICE:${PN} += "${@bb.utils.contains('PACKAGECONFIG', 'monitor', '${MONITOR_TMPL}', '', d)}"

MONITOR_TGTFMT = "host-postd-monitor@{0}.service"
MONITOR_FMT = "../${MONITOR_TMPL}:multi-user.target.wants/${MONITOR_TGTFMT}"

SYSTEMD_LINK:${PN} += "${@bb.utils.contains('PACKAGECONFIG', 'monitor', compose_list(d, 'MONITOR_FMT', 'OBMC_HOST_INSTANCES'), '', d)}"
SYSTEMD_LINK[vardeps] += "${@bb.utils.contains('PACKAGECONFIG', 'monitor', 'OBMC_HOST_INSTANCES', '', d)}"
