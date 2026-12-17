SUMMARY = "PCIe Virtual Network Driver Loader"
DESCRIPTION = "This recipe installs a systemd service and script to automatically load the PCIe virtual network driver at boot time. The service ensures that the virtual NIC is available early in the startup process, enabling network-dependent services to function correctly."

LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

inherit systemd obmc-phosphor-systemd

RDEPENDS:${PN} += "bash"

SRC_URI += " \
    file://pci_ep.sh \
    file://00-bmc-eth2.network \
"

SYSTEMD_SERVICE:${PN} = "pci-ep.service"

do_install() {
    install -d ${D}/${bindir}
    install -m 0755 ${UNPACKDIR}/pci_ep.sh ${D}/${bindir}

    install -d ${D}${sysconfdir_native}/systemd/network/
    install -m 0644 ${UNPACKDIR}/00-bmc-eth2.network ${D}${sysconfdir_native}/systemd/network
}
