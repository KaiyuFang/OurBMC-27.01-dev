SUMMARY = "udev rules for MTD partitions"
DESCRIPTION = "Creates /dev/mtd/<name> symlinks so the BMC flash partitions can \
be referenced by name, as the Phytium flash layout and the update scripts expect."
LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://${COREBASE}/meta/files/common-licenses/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

S = "${UNPACKDIR}"
SRC_URI += "file://76-mtd-partitions.rules"

RDEPENDS:${PN} += "udev"

inherit allarch

do_install() {
	install -d ${D}/${nonarch_base_libdir}/udev/rules.d
	install -m 0644 ${UNPACKDIR}/76-mtd-partitions.rules ${D}/${nonarch_base_libdir}/udev/rules.d
}
