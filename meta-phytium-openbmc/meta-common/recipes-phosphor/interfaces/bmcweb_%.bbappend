FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

BMCWEB_HTTP_BODY_LIMIT ?= "65"
BMCWEB_HTTP_BODY_LIMIT:df-phosphor-mmc = "80"

EXTRA_OEMESON:append = " \
                         -Dhttp-body-limit=${BMCWEB_HTTP_BODY_LIMIT} \
                         -Drest=enabled \
                         -Dvm-websocket=disabled \
                         -Dvm-nbdproxy=enabled \
                         -Dredfish-audit-logger=enabled \
                         -Dredfish-ras-log=enabled \
                         -Dredfish-updateservice-use-dbus=disabled \
"

SRC_URI = " \
    git://gitee.com/ourbmc/bmcweb.git;protocol=https;branch=master \
    file://run-ptest \
    file://0001-build-with-openssl4-sdbusplus-and-boost-1.92.patch \
"
SRCREV = "720f4e6db67ccfbf99defd5fd2312dd6d9d53e8f"

RDEPENDS:${PN}:remove = "jsnbd"
RDEPENDS:${PN}:append = " virtual-media"

# RAS Log Depends
DEPENDS += "libcper json-c"

# The OurBMC fork (720f4e6d) predates these upstream bmcweb options; its
# meson.options has no http-zstd / redfish-allow-rotational-fans /
# redfish-eventlog-location, so meson setup would fail on unknown options.
PACKAGECONFIG:remove = "http-zstd redfish-allow-rotational-fans redfish-eventlog-managers"

# Also clear the definitions: base.bbclass still emits the "disabled" arg for
# every defined PACKAGECONFIG entry that is not enabled, and meson rejects
# unknown options regardless of their value.
PACKAGECONFIG[http-zstd] = ""
PACKAGECONFIG[redfish-allow-rotational-fans] = ""
PACKAGECONFIG[redfish-eventlog-managers] = ""

