FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += " \
    file://setup-local-eid.conf \
    file://mctp-config.sh \
    file://i2c_mctp \
"

FILES:${PN} += " \
    ${systemd_system_unitdir}/* \
    /etc/default/obmc/ \
"
do_install:append() {
    override_dir=${D}${systemd_system_unitdir}/mctpd.service.d
    install -d ${override_dir}
    install -d ${D}${datadir}/mctp
    install -m 0644 ${UNPACKDIR}/setup-local-eid.conf \
            ${override_dir}/setup-local-eid.conf
    install -m 0755 ${UNPACKDIR}/mctp-config.sh \
            ${D}${datadir}/mctp/

    install -d ${D}/etc/default/obmc
    install -m 0644 ${UNPACKDIR}/i2c_mctp ${D}/etc/default/obmc/
}
