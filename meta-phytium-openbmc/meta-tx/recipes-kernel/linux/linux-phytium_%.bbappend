FILESEXTRAPATHS:append := ":${THISDIR}/${PN}/phytium-${LINUX_VERSION}"

SRC_URI:append = " \
                   file://phytium-bmc-${MACHINE}.dts \
                   file://${MACHINE}.cfg \
"
