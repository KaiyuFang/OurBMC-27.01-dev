FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

# Download the PCI IDs database in compressed format.
# Renaming to .bin prevents the system from auto decompressing the file.
# To update the database, run:
#     wget -O pci_info.bin "https://pci-ids.ucw.cz/v2.2/pci.ids.gz"

SRC_URI:append = " file://pci_info.bin "

do_install:append() {
    mkdir -p ${D}${datadir}
    install -m 0644 ${UNPACKDIR}/pci_info.bin ${D}${datadir}/pci.ids.gz
}
