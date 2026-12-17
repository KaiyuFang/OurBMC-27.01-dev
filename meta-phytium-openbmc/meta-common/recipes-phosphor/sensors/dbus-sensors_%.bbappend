FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

PACKAGECONFIG = " \
    adcsensor \
    fansensor \
    hwmontempsensor \
    intrusionsensor \
    ipmbsensor \
    psusensor \
    "

SRC_URI += "\
            file://0001-applied-0001-0003-0005-apply-ok.patch \
            file://0002-rebase-0002-FanMain-Phytium-fan.patch \
            file://0003-rebase-0004-HwmonTemp-SCMI.patch \
            file://0004-rebase-0006-IpmbSensor-CommandData.patch \
            file://0005-rebase-0007-mctp-power-state-binding.patch \
            file://0006-rebase-0008-intrusion-match-lifetime.patch \
"
