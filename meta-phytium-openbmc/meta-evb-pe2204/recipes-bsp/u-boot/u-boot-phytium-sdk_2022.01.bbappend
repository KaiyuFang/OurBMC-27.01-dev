FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

BL32_BINARY = "trusted_bmc_bl32_v1-1.bin"
PREBUILT_UBOOT_BINARY ?= "u-boot-evb-pe2204.bin"

SRC_URI:append = " \
    ${@" file://${PREBUILT_UBOOT_BINARY} " if d.getVar("PREBUILT_UBOOT_BINARY") else ""} \
    ${@" file://${BL32_BINARY} " if d.getVar("BL32_BINARY") else ""} \
"

USE_PREBUILT_UBOOT = "${@'1' if d.getVar('PREBUILT_UBOOT_BINARY') else '0'}"

do_configure:prepend() {
    if [ "${USE_PREBUILT_UBOOT}" = "1" ]; then
        bbnote "Skipping do_configure as prebuilt U-Boot binary is used"
        exit 0
    fi
}

do_compile:prepend() {
    if [ "${USE_PREBUILT_UBOOT}" = "1" ]; then
        install -d ${B}
        install -m 0644 ${UNPACKDIR}/${PREBUILT_UBOOT_BINARY} ${B}/${UBOOT_BINARY}
        bbnote "Skipping do_compile as prebuilt U-Boot binary is used"
        exit 0
    fi
}

do_deploy:append() {
    cd ${DEPLOYDIR}
    if [ -n "${BL32_BINARY}" ]; then
        dd if=${UNPACKDIR}/${BL32_BINARY} of=${BL32_BINARY} bs=1k conv=notrunc
        ln -sf ${BL32_BINARY} ${TPCM_IMAGE}
    fi
}
