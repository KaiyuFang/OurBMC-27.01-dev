FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

PACKAGECONFIG:remove = " only-run-apr-on-power-loss"

HOST_DEFAULT_TARGETS += "\
    obmc-host-start@{}.target.requires/obmc-power-start@{}.service \
    obmc-host-shutdown@{}.target.requires/obmc-softoff@{}.service \
    obmc-host-force-warm-reboot@{}.target.requires/obmc-reset@{}.service \
    obmc-host-warm-reboot@{}.target.requires/obmc-softoff@{}.service \
    obmc-host-warm-reboot@{}.target.requires/phosphor-reboot-host@{}.service \
    obmc-host-reboot@{}.target.requires/obmc-softoff@{}.service \
"

HOST_DEFAULT_TARGETS:remove = " \
    obmc-host-start@{}.target.requires/obmc-host-startmin@{}.target \
    obmc-host-start@{}.target.requires/phosphor-reset-host-reboot-attempts@{}.service \
    obmc-host-shutdown@{}.target.requires/obmc-host-stop@{}.target \
    obmc-host-warm-reboot@{}.target.requires/xyz.openbmc_project.Ipmi.Internal.SoftPowerOff.service \
    obmc-host-force-warm-reboot@{}.target.requires/obmc-host-stop@{}.target \
    obmc-host-force-warm-reboot@{}.target.requires/phosphor-reboot-host@{}.service \
    obmc-host-warm-reboot@{}.target.requires/obmc-host-force-warm-reboot@{}.target \
    obmc-host-reboot@{}.target.requires/obmc-host-shutdown@{}.target \
"

CHASSIS_DEFAULT_TARGETS:remove = " \
    obmc-chassis-poweron@{}.target.requires/obmc-power-start@{}.service \
    obmc-chassis-poweroff@{}.target.requires/obmc-power-stop@{}.service \
    obmc-chassis-poweroff@{}.target.requires/obmc-powered-off@{}.service \
    obmc-host-shutdown@{}.target.requires/obmc-chassis-poweroff@{}.target \
"

SYSTEMD_SERVICE:${PN}-host += "obmc-softoff@.service obmc-reset@.service"

SRC_URI += "\
            file://0001-rebase-0001-chassis-target-service-0002-LastStateOn-flag.patch \
            file://host-reboot \
            file://phosphor-reset-host-running@.service \
            file://phosphor-reset-chassis-running@.service \
            file://obmc-host-start@.target \
            file://obmc-host-shutdown@.target \
"
do_install:append() {
    install -m 0644 ${UNPACKDIR}/*.service ${D}${systemd_system_unitdir}
    install -m 0644 ${UNPACKDIR}/*.target ${D}${systemd_system_unitdir}
    install -m 0755 ${UNPACKDIR}/host-reboot ${D}${libexecdir}/phosphor-state-manager
}
