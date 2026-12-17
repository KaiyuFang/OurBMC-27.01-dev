FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

inherit systemd

SRC_URI += "file://0001-asn1-Modify-structure-counter64-byte-size.patch"

EXTRA_OECONF += "\
    --with-default-snmp-version='3' \
    --with-logfile='/var/log/snmpd.log' \
    --enable-privacy \
    --enable-md5 \
    --enable-daemons-syslog-as-default \
    "
