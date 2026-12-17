FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI += "\
    file://0001-Added-CPER-discrete-sensor-attribute-recognition.patch \
    file://0002-user_mgmt-Add-default-PasswordExpirationDays-value.patch \
    "

PACKAGECONFIG:remove = " softoff"
PACKAGECONFIG:append = " dynamic-sensors hybrid-sensors"

RDEPENDS:${PN}:remove = "phosphor-watchdog"

SOFT_FMT = ""
