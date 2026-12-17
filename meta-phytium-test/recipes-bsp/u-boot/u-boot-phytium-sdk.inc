# Common configuration for the Phytium SDK U-Boot, fetched from the OurBMC
# community tree (https://gitee.com/ourbmc/uboot, Apache-2.0 / MIT licensed).

SECTION = "bootloaders"
DEPENDS += "flex-native bison-native xxd-native kern-tools-native"

LICENSE = "GPL-2.0-or-later"
LIC_FILES_CHKSUM = "file://README;md5=143dc7979c75947f505dc9950cc49ed7"

SRC_URI = "git://gitee.com/ourbmc/uboot.git;branch=v2022.01-Phytium-OurBMC;protocol=https"
SRCREV = "6079e90e7f323eb6662d66a12ae567e2209b7d19"

B = "${WORKDIR}/build"

PV = "2022.01+git${SRCPV}"
do_configure[cleandirs] = "${B}"

# The v2022.01 based Phytium tree has no 'u-boot-initial-env' target.
UBOOT_INITIAL_ENV = ""
UBOOT_LOCALVERSION = ""
