SUMMARY = "Linux kernel for Phytium E2000 (PE2201) BMCs"
DESCRIPTION = "Linux kernel for the Phytium E2000 family, taken from the \
OurBMC community kernel tree (https://gitee.com/ourbmc/linux)."
SECTION = "kernel"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://COPYING;md5=6bc538ed5bd9a7fc9398086aedcd7e46"

LINUX_VERSION ?= "6.6"
KBRANCH ?= "dev-6.6"
SRCREV ?= "6b2f2e0b5d680d3c6fb5acb904a07fb549865431"

KSRC ?= "git://gitee.com/ourbmc/linux.git;protocol=https;branch=${KBRANCH}"
SRC_URI += "${KSRC}"
SRC_URI += " \
    file://defconfig \
    file://pe2201-bmc.dtsi \
    file://openbmc-pe2201-flash-layout.dtsi \
    file://phytium-bmc-${MACHINE}.dts \
"


PROVIDES += "virtual/kernel"

KCONFIG_MODE = "--alldefconfig"

LINUX_VERSION_EXTENSION ?= "-${SRCREV}"
PV = "${LINUX_VERSION}+git${SRCPV}"

inherit kernel kernel-fit-extra-artifacts
require recipes-kernel/linux/linux-yocto.inc

# Upstream OpenBMC master builds the plain Image here; the FIT image that
# U-Boot boots is assembled by the linux-yocto-fitimage recipe (see
# KERNEL_CLASSES above).

# The kernel tree ships the BMC device trees outside of arch/arm64/boot/dts,
# and its phytium/Makefile only lists the demo boards, so install the BMC dt
# sources and register the one for this machine.  Doing this here keeps the
# layer free of patches against a pinned SRCREV.
do_patch:append() {
	dtsdir=${S}/arch/arm64/boot/dts/phytium
	install -d ${dtsdir}
	cp -f ${UNPACKDIR}/pe2201-bmc.dtsi \
	      ${UNPACKDIR}/openbmc-pe2201-flash-layout.dtsi \
	      ${UNPACKDIR}/phytium-bmc-${MACHINE}.dts \
	      ${dtsdir}/
	grep -q 'phytium-bmc-${MACHINE}.dtb' ${dtsdir}/Makefile || \
	    echo 'dtb-$(CONFIG_ARCH_PHYTIUM) += phytium-bmc-${MACHINE}.dtb' >> ${dtsdir}/Makefile
}
