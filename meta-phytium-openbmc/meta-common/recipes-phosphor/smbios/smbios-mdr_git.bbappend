FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

PACKAGECONFIG:append = " smbios-ipmi-blob"

EXTRA_OEMESON:append = " \
    -Dfirmware-inventory-dbus=enabled \
    -Dexpose-firmware-component-name=enabled \
"

SRC_URI += "\
            file://0001-applied-0001-buildDate-0004-mdrv2-entry-point.patch \
            file://0002-rebase-0002-cache-tables.patch \
            file://0003-rebase-0003-firmware-inventory-type-45.patch \
"
