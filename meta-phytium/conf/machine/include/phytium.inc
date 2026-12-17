#@TYPE: Configuration
#@NAME: phytium
#@DESCRIPTION: Common machine configuration for the phytium

PREFERRED_PROVIDER_virtual/kernel ?= "linux-phytium"
PREFERRED_PROVIDER_virtual/bootloader ?= "u-boot-phytium-sdk"
PREFERRED_PROVIDER_u-boot ?= "u-boot-phytium-sdk"
PREFERRED_PROVIDER_u-boot-fw-utils ?= "u-boot-fw-utils-phytium-sdk"

# Upstream OpenBMC master no longer accepts "fitImage" as a KERNEL_IMAGETYPE:
# the kernel recipe builds a plain Image and the linux-yocto-fitimage recipe
# wraps kernel + initramfs + dtb into the FIT image that U-Boot loads.
# Same per-architecture override form as meta-aspeed/conf/machine/include/aspeed.inc.
KERNEL_IMAGETYPE ?= "zImage"
KERNEL_IMAGETYPE:aarch64 ?= "Image"
KERNEL_IMAGETYPES ?= "zImage"
KERNEL_IMAGETYPES:aarch64 ?= "Image"
KERNEL_CLASSES ?= "kernel-fit-extra-artifacts"

WKS_FILE ?= "emmc-phytium.wks.in"
WKS_FILE_DEPENDS ?= " \
    phosphor-hostfw-image \
    virtual/bootloader \
    virtual/kernel \
"
WKS_HOSTFW_SIZE ?= "5G"
IMAGE_BOOT_FILES ?= "fitImage-${INITRAMFS_IMAGE}-${MACHINE}-${MACHINE};fitImage"

SOC_FAMILY ?= "phytium"
include conf/machine/include/soc-family.inc

MACHINEOVERRIDES =. "phytium:"

MACHINE_EXTRA_RDEPENDS += "udev-mtd-partitions"

DEFAULTTUNE ?= "armv8a"
require conf/machine/include/arm/arch-armv8a.inc

# The offsets of different components in one 64MB flash chip.
FLASH_SIZE ?= "65536"
FLASH_UBOOT_OFFSET ?= "0"
FLASH_MANIFEST_OFFSET:flash-65536 ?= "2944"
FLASH_UBOOT_ENV_OFFSET:flash-65536 ?= "3008"
FLASH_KERNEL_OFFSET:flash-65536 ?= "3072"
FLASH_ROFS_OFFSET:flash-65536 ?= "16384"
FLASH_RWFS_OFFSET:flash-65536 ?= "57344"

UBOOT_ENTRYPOINT ?= "0x80080000"
UBOOT_LOADADDRESS ?= "0x80080000"
UBOOT_DTB_LOADADDRESS ?= "0x82000000"

TARGET_FPU = "${@bb.utils.contains('TUNE_FEATURES', [ 'aarch64', 'armv8a' ], 'hard', 'soft', d)}"

require conf/machine/include/obmc-bsp-common.inc

PHOSPHOR_VOLATILE_VARLOG = "1"
PHOSPHOR_VOLATILE_VARLOG:df-phosphor-mmc = "0"
