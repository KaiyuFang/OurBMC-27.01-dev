FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI += "\
            file://0001-bios-cpld-mcu-Added-CPLD-and-MCU-firmware-updates.patch \
            file://0002-image_manager-Add-unsafe-mode-for-updating-host-BIOS.patch \
            file://update-cpld.sh \
            file://bios_flash.sh \
            file://progress_monitoring.sh \
            file://update-mcu.sh \
"

RDEPENDS:${PN}-updater += "\
                           bash \
                           ${@bb.utils.contains('PACKAGECONFIG', 'update-cpld', 'loadsvf', '', d)} \
                           ${@bb.utils.contains('PACKAGECONFIG', 'update-mcu', 'lt-update', '', d)} \
"
SYSTEMD_ENVIRONMENT_FILE:${PN}-updater:append := " obmc/update"

PACKAGECONFIG[update-cpld] = "-Dhost-cpld-upgrade=enabled, -Dhost-cpld-upgrade=disabled"
SYSTEMD_SERVICE:${PN}-updater += "${@bb.utils.contains('PACKAGECONFIG', 'update-cpld', \
                                                       'obmc-update-cpld@.service', '', d)}"

PACKAGECONFIG[update-mcu] = "-Dmcu-upgrade=enabled, -Dmcu-upgrade=disabled"
SYSTEMD_SERVICE:${PN}-updater += "${@bb.utils.contains('PACKAGECONFIG', 'update-mcu', \
                                                       'obmc-update-mcu@.service', '', d)}"

PACKAGECONFIG[unsafe-bios-update] = "-Dunsafe-bios-update=enabled, -Dunsafe-bios-update=disabled"

# https://github.com/openbmc/docs/blob/master/designs/code-update.md
PACKAGECONFIG:remove = "software-update-dbus-interface"

do_install:append() {
    # intsall cpld update script
    install -m 0755 ${UNPACKDIR}/update-cpld.sh ${D}/usr/local/update-cpld.sh

    # intsall bios update script
    install -m 0755 ${UNPACKDIR}/bios_flash.sh ${D}/usr/local/bios_flash.sh
    install -m 0755 ${UNPACKDIR}/progress_monitoring.sh ${D}/usr/local/progress_monitoring.sh

    # intsall mcu update script
    install -m 0755 ${UNPACKDIR}/update-mcu.sh ${D}/usr/local/update-mcu.sh
}
