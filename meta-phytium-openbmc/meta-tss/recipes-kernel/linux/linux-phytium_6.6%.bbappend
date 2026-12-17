FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI += "\
            file://phytium-bmc-e2tss.dts \
            file://e2tss.cfg \
"
