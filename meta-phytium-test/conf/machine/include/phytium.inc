#@TYPE: Machine
#@NAME: phytium
#@DESCRIPTION: Common machine configuration for Phytium E2000 family BMCs

# Derived from the OurBMC community layer "meta-phytium"
# (https://gitee.com/ourbmc/openbmc, branch OurBMC-26.07), which is licensed
# under Apache-2.0 / MIT.  Only the parts that upstream OpenBMC master requires
# have been changed; see README for the list of adaptations.

PREFERRED_PROVIDER_virtual/kernel ?= "linux-phytium"
PREFERRED_PROVIDER_virtual/bootloader ?= "u-boot-phytium-sdk"
PREFERRED_PROVIDER_u-boot ?= "u-boot-phytium-sdk"
PREFERRED_PROVIDER_u-boot-fw-utils ?= "u-boot-fw-utils-phytium-sdk"

# Upstream OpenBMC master no longer accepts "fitImage" as a KERNEL_IMAGETYPE:
# the kernel recipe builds a plain Image and the linux-yocto-fitimage recipe
# wraps kernel + initramfs + dtb into the FIT image that U-Boot loads.
#
# conf/machine/include/obmc-bsp-common.inc is required from local.conf, that is
# before this file, so a plain "KERNEL_IMAGETYPE ?= "Image"" would lose to the
# "zImage" default there.  Use the same per-architecture override form that
# meta-aspeed/conf/machine/include/aspeed.inc uses.
KERNEL_IMAGETYPE ?= "zImage"
KERNEL_IMAGETYPE:aarch64 ?= "Image"
KERNEL_IMAGETYPES ?= "zImage"
KERNEL_IMAGETYPES:aarch64 ?= "Image"
KERNEL_CLASSES ?= "kernel-fit-extra-artifacts"

SOC_FAMILY ?= "phytium"
include conf/machine/include/soc-family.inc

MACHINEOVERRIDES =. "phytium:"

MACHINE_EXTRA_RDEPENDS += "udev-mtd-partitions"

DEFAULTTUNE ?= "armv8a"
require conf/machine/include/arm/arch-armv8a.inc

# The offsets of the different components in one 64MB flash chip, in KiB.
# Strong assignment: obmc-bsp-common.inc already provides a "?=" 32768 default
# from local.conf, so "?=" here would be ignored.  A board with a different
# flash can override this in its own machine conf, as evb-ast2600 does.
FLASH_SIZE = "65536"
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

# conf/machine/include/obmc-bsp-common.inc is pulled in from
# conf/templates/default/local.conf.sample, as the other OpenBMC master machine
# templates do.
