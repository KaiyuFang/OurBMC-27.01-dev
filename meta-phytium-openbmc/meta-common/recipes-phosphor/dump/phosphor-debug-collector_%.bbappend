FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI += " \
    file://0001-Supports-faultlog-overload-and-upper-limit-managemen.patch \
    "

DEPENDS += "nlohmann-json"
