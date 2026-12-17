FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

PACKAGECONFIG:append = " flash_bios unsafe-bios-update"
PACKAGECONFIG:append:pe2201 = " update-cpld"
