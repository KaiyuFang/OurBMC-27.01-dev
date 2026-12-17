FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI += "\
            file://yaml \
            file://meson.build \
            file://meson.options \
"

do_configure:prepend() {
    # Update YAML configuration
    cp -rf ${UNPACKDIR}/yaml ${S}
    cp -rf ${UNPACKDIR}/meson.* ${S}
    cd ${S}/gen && ./regenerate-meson
}

do_write_config[depends] = ""
addtask write_config after do_unpack do_patch before do_configure
