FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI = "git://gitee.com/ourbmc/webui.git;protocol=https;branch=WebUI-2026.01"
SRCREV = "bedf67580701bc5d62119766a6267fc28a414d46"

EXTRA_ENV = " \
    VUE_APP_VIRTUAL_MEDIA_LIST_ENABLED=true \
    VUE_APP_HARDWARE_STATUS_POWER=false \
"
EXTRA_OENPM = "-- --mode ourbmc"

do_compile() {
    cd ${S}
    rm -rf node_modules
    npm --loglevel info --proxy=${http_proxy} --https-proxy=${https_proxy} install
    ${EXTRA_ENV} npm run build ${EXTRA_OENPM}
}
