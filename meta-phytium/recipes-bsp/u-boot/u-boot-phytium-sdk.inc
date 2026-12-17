SECTION = "bootloaders"
DEPENDS += "flex-native bison-native xxd-native"

LICENSE = "GPL-2.0-or-later"
LIC_FILES_CHKSUM = "file://README;md5=143dc7979c75947f505dc9950cc49ed7"

SRC_URI = "git://gitee.com/ourbmc/uboot.git;branch=v2022.01-Phytium-OurBMC;protocol=https"
SRCREV = "d2f0c4f1408b217b5b06e2c12f38986141070c5e"

B = "${WORKDIR}/build"

PV = "2022.01+git${SRCPV}"
do_configure[cleandirs] = "${B}"

# We don't have 'u-boot-initial-env' target in our u-boot version
UBOOT_INITIAL_ENV = ""

# This configuration is currently not in use.
UBOOT_LOCALVERSION = ""
