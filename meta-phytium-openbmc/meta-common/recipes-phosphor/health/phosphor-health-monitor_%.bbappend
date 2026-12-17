FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI:append = " file://bmc_health_config.json"

STORAGE_RW_PATH ?= "/run/initramfs/rw"
STORAGE_RW_PATH:df-phosphor-mmc ?= "/home"

do_install:prepend() {
    sed -i "s#STORAGE_RW_PATH#${STORAGE_RW_PATH}#g" ${UNPACKDIR}/bmc_health_config.json
}
