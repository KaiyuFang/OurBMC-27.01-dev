FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

EXTRA_OEMESON:append = " \
                         -Dfru-device-16bitdetectmode="MODE_2" \
"

SRC_URI:append = " \
                   file://0001-rebase-0001-multi-binary-FRU.patch \
                   file://0002-rebase-0002-cooling-cooled-by-associations.patch \
                   file://0003-rebase-0003-I2C-mux-bus-mapping.patch \
                   file://0004-add-missing-includes-for-fru_device.patch \
                   file://configurations \
                   file://Great_Wall_PSU.json \
                   file://Phytium_BMC.json \
                   file://Pcie_ConnectX6.json \
"

do_install:append() {
    entity=${D}${datadir}/entity-manager/configurations
    rm -rf ${entity}/*.json

    install -d ${entity}
    install -m 0644 ${UNPACKDIR}/configurations/*.json ${entity}

    install -m 0644 ${UNPACKDIR}/Great_Wall_PSU.json ${entity}
    install -m 0644 ${UNPACKDIR}/Phytium_BMC.json ${entity}
    install -m 0644 ${UNPACKDIR}/Pcie_ConnectX6.json ${entity}
}
