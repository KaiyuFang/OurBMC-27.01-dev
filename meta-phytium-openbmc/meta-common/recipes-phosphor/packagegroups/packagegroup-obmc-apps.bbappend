RDEPENDS:${PN}-sensors = " \
        dbus-sensors \
        phosphor-virtual-sensor \
"
RDEPENDS:${PN}-inventory = " entity-manager"
RDEPENDS:${PN}-logging:append = " \
        phosphor-hostlogger \
        phosphor-post-code-manager \
        phosphor-host-postd \
        phosphor-sel-logger \
"
RDEPENDS:${PN}-fan-control:remove = " phosphor-fan-monitor"
