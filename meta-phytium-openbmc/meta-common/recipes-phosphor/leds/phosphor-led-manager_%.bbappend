FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

# phosphor-led-manager now only reads JSON (led-group-config.json); the
# use-yaml PACKAGECONFIG and the led.yaml parser were removed upstream.
# Ship our group layout as the default JSON config.
SRC_URI += "file://led-group-config.json"

do_install:append() {
    install -d ${D}${datadir}/phosphor-led-manager
    install -m 0644 ${UNPACKDIR}/led-group-config.json \
        ${D}${datadir}/phosphor-led-manager/led-group-config.json
}
