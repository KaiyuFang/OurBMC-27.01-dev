require u-boot-phytium-sdk.inc
require recipes-bsp/u-boot/u-boot.inc

SUMMARY = "U-Boot bootloader fw_printenv/setenv utilities"
DEPENDS += "mtd-utils"

PROVIDES = "u-boot-fw-utils"
RPROVIDES:${PN} += "u-boot-fw-utils"

SRC_URI += "file://fw_env_pe2201.config"

INSANE_SKIP:${PN} = "already-stripped"
EXTRA_OEMAKE:class-target = 'CROSS_COMPILE=${TARGET_PREFIX} CC="${CC} ${CFLAGS} ${LDFLAGS}" HOSTCC="${BUILD_CC} ${BUILD_CFLAGS} ${BUILD_LDFLAGS}" V=1'
EXTRA_OEMAKE:class-cross = 'HOSTCC="${CC} ${CFLAGS} ${LDFLAGS}" V=1'

do_compile() {
	oe_runmake -C ${S} O=${B} ${UBOOT_MACHINE}
	oe_runmake -C ${S} O=${B} envtools
}

do_install() {
	install -d ${D}${base_sbindir}
	install -m 755 ${B}/tools/env/fw_printenv ${D}${base_sbindir}/fw_printenv
	ln -sf fw_printenv ${D}${base_sbindir}/fw_setenv

	install -d ${D}${sysconfdir}
	install -m 644 ${UNPACKDIR}/fw_env_pe2201.config ${D}${sysconfdir}/fw_env.config
}

PACKAGE_ARCH = "${MACHINE_ARCH}"
BBCLASSEXTEND = "cross nativesdk"

# u-boot.inc sets FILES: for the bootloader packages, so the fw_printenv /
# fw_setenv utilities installed above would fall outside every package and trip
# the 'installed but not shipped' QA check.  Ship them explicitly.
FILES:${PN} = "${base_sbindir}/fw_printenv ${base_sbindir}/fw_setenv ${sysconfdir}/fw_env.config"
