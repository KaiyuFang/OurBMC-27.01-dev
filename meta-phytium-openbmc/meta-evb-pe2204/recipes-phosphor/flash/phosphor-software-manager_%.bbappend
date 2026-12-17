FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

# Instead of shipping a whole local copy of obmc-flash-bmc, apply a patch on
# top of the upstream script (phosphor-bmc-code-mgmt, bmc/obmc-flash-bmc).
SRC_URI += "file://0001-obmc-flash-bmc-tolerate-a-device-mapper-root-and-bin.patch"
