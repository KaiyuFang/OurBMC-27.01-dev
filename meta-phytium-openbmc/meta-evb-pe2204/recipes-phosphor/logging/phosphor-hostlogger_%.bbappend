FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

CUSTOM_CONFIGS = ""
DEFAULT_INSTANCE = "ttyAMA2"
SRC_URI:append:pe2201 = " file://ttyAMA2.conf"
