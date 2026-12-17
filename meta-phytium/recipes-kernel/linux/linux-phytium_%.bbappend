FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

FLASH_LAYOUT:pe2201 = "openbmc-pe2201-flash-layout.dtsi"

SRC_URI:append = " file://${FLASH_LAYOUT}"

do_configure:prepend() {
    cp -f ${UNPACKDIR}/*.dts ${STAGING_KERNEL_DIR}/arch/arm64/boot/dts/phytium
    cp -f ${UNPACKDIR}/*.dtsi ${STAGING_KERNEL_DIR}/arch/arm64/boot/dts/phytium
}

python() {
    linux_version = d.getVar('LINUX_VERSION')
    if len(linux_version) > 0 :

        machine_overrides = d.getVar('MACHINEOVERRIDES')
        new_override = ":phytium-" + linux_version

        new_overrides = machine_overrides + new_override

        d.setVar('MACHINEOVERRIDES', new_overrides)
}
