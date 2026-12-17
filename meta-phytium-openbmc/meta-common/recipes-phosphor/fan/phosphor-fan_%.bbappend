FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

PACKAGECONFIG:append = " json"
PACKAGECONFIG:remove = " monitor presence sensor-monitor"
SYSTEMD_SERVICE:${PN}-presence-tach:remove = " ${TMPL_TACH}"
SYSTEMD_SERVICE:${PN}-monitor:remove = "${TMPL_MONITOR}"
SYSTEMD_SERVICE:${PN}-sensor-monitor:remove = "sensor-monitor.service"

PACKAGECONFIG[control] = "\
    -Dcontrol-service=enabled \
    -Dmachine-name=${PKG_DEFAULT_MACHINE}, \
    -Dcontrol-service=disabled, \
    , \
"

# Note:
# Manual mode is only a reference code, you can modify the code to support
# switching between different modes.
SRC_URI += "\
            file://0001-json_config-Change-the-search-order-for-Compatible.patch \
            file://0002-add-manual-monitor-mode-action-and-extend-DBus-inter.patch \
            file://phosphor-fan-control@.service \
            file://events.json \
            file://fans.json \
            file://groups.json \
            file://zones.json \
            file://com.phytium.Hardware.Chassis.Model.TX16 \
            file://com.phytium.Hardware.Chassis.Model.TX32 \
            file://com.phytium.Hardware.Chassis.Model.TX64 \
            file://com.phytium.Hardware.Chassis.Model.TSS \
"

COMPATIBLE_NAMES = "com.phytium.Hardware.Chassis.Model.TX16 \
                    com.phytium.Hardware.Chassis.Model.TX32 \
                    com.phytium.Hardware.Chassis.Model.TX64 \
                    com.phytium.Hardware.Chassis.Model.TSS \
"

do_install:append() {
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${UNPACKDIR}/phosphor-fan-control@.service ${D}${systemd_system_unitdir}

    install -d ${D}${datadir}/phosphor-fan-presence/control
    install -m 0644 ${UNPACKDIR}/*.json ${D}${datadir}/phosphor-fan-presence/control

    for config in ${COMPATIBLE_NAMES}
    do
        install -d ${D}${datadir}/phosphor-fan-presence/control/${config}
        if [ -n "$(ls -A ${UNPACKDIR}/${config})" ]
        then
            install -m 0644 ${UNPACKDIR}/${config}/*.json ${D}${datadir}/phosphor-fan-presence/control/${config}
        fi
    done
}
