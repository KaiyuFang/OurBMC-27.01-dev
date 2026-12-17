require u-boot-phytium-sdk.inc

UBOOT_MAKE_TARGET ?= "DEVICE_TREE=${UBOOT_DEVICETREE}"

require u-boot-phytium.inc

require phytium-pbf.inc

PROVIDES += "u-boot"
DEPENDS += "bc-native dtc-native"

SRC_URI:append:pe220x-ddr1g = " file://ddr1g-example.cfg"

SRC_URI:append:df-phosphor-mmc = " \
    file://u-boot-env-mmc.txt \
    file://mmc.cfg \
"
UBOOT_ENV_SIZE:df-phosphor-mmc = "0x10000"
UBOOT_ENV:df-phosphor-mmc = "u-boot-env"
UBOOT_ENV_SUFFIX:df-phosphor-mmc = "bin"
UBOOT_ENV_TXT:df-phosphor-mmc = "u-boot-env-mmc.txt"

do_compile:append() {
    if [ -n "${UBOOT_ENV}" ]
    then
        # Generate redundant environment image
        ${B}/tools/mkenvimage -r -s ${UBOOT_ENV_SIZE} -o ${UNPACKDIR}/${UBOOT_ENV_BINARY} ${UNPACKDIR}/${UBOOT_ENV_TXT}
    fi
}

SRC_URI += "file://0001-mmc-Add-Phytium-PE2201-MMC-SD-driver-support.patch"
