require u-boot-phytium-sdk.inc
require recipes-bsp/u-boot/u-boot.inc
require phytium-pbf.inc

PROVIDES += "u-boot"
DEPENDS += "bc-native dtc-native"

# The Phytium tree compiles its own dtb into the loader image.
UBOOT_MAKE_TARGET = "DEVICE_TREE=${UBOOT_DEVICETREE}"

# PE2201 needs the Phytium MMC/eMMC driver, which is not upstream in this
# v2022.01 based tree.  Same patch as the OurBMC community layer carries.
SRC_URI += "file://0001-mmc-Add-Phytium-PE2201-MMC-SD-driver-support.patch"
