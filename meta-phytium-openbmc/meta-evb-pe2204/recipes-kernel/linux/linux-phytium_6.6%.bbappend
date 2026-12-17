FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

FLASH_LAYOUT:pe2201 = "openbmc-pe2204-flash-layout.dtsi"

SRC_URI:append = " \
    file://phytium-bmc-${MACHINE}.dts \
    file://${MACHINE}.cfg \
    file://pe2204-bmc.dtsi \
"
