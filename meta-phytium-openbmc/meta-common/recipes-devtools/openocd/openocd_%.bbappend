FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

FILES:${PN} += " \
  ${datadir}/openocd/* \
  ${bindir}/openocd \
  "

DEPENDS += " libgpiod "
RDEPENDS:${PN} += " bash "

SRC_URI = " \
    git://gitee.com/ourbmc/phyocd.git;protocol=http;name=openocd;branch=master \
    git://repo.or.cz/r/git2cl.git;protocol=http;destsuffix=tools/git2cl;name=git2cl;branch=master \
    git://github.com/msteveb/jimtcl.git;protocol=https;destsuffix=${BB_GIT_DEFAULT_DESTSUFFIX}/jimtcl;name=jimtcl;branch=master \
    git://repo.or.cz/r/libjaylink.git;protocol=http;destsuffix=${BB_GIT_DEFAULT_DESTSUFFIX}/src/jtag/drivers/libjaylink;name=libjaylink;branch=master \
"
SRCREV_openocd = "c8d6e1bfe725704a5e5ed6dca4ab57bd6622c3df"
SRC_URI += " \
            file://interface.cfg \
            file://post.sh \
            file://pre.sh \
            file://targets \
            "

inherit obmc-phosphor-systemd

SYSTEMD_ENVIRONMENT_FILE:${PN} := "remote-debug"

SYSTEMD_SERVICE:${PN} = "start-remote-debug.service"

EXTRA_OECONF = " \
                 --enable-internal-jimtcl \
                 --enable-ftdi=no \
                 --enable-ftdi-cjtag=no \
                 --enable-ch347=no \
                 --enable-cklink=no \
                 --enable-stlink=no \
                 --enable-ti-icdi=no \
                 --enable-ulink=no \
                 --enable-angie=no \
                 --enable-usb-blaster-2=no \
                 --enable-ft232r=no \
                 --enable-vsllink=no \
                 --enable-xds110=no \
                 --enable-osbdm=no \
                 --enable-opendous=no \
                 --enable-armjtagew=no \
                 --enable-rlink=no \
                 --enable-usbprog=no \
                 --enable-esp-usb-jtag=no \
                 --enable-eud=no \
                 --enable-cmsis-dap-v2=no \
                 --enable-cmsis-dap=no \
                 --enable-nulink=no \
                 --enable-kitprog=no \
                 --enable-usb-blaster=no \
                 --enable-presto=no \
                 --enable-openjtag=no \
                 --enable-dmem=no \
                 --enable-sysfsgpio=no \
                 --enable-remote-bitbang=no \
                 --enable-linuxspidev=no \
                 --enable-buspirate=no \
                 --enable-dummy=no \
                 --enable-vdebug=no \
                 --enable-jtag-dpi=no \
                 --enable-jtag-vpi=no \
                 --enable-rshim=no \
                 --enable-xlnx-xvc=no \
                 --enable-jlink=no \
                 --enable-cmsis-dap-tcp=no \
                 --enable-xvc=no \
                 --with-version-suffix=OurBMC \
                 --disable-werror \
               "

do_install:append() {
    rm -rf ${D}/${datadir}/phyocd/
    install -d ${D}${datadir}/openocd
    install -m 0755 ${UNPACKDIR}/*.sh ${D}/${datadir}/openocd/
    install -d ${D}${datadir}/openocd/scripts/
    install -m 0755 ${UNPACKDIR}/*.cfg ${D}/${datadir}/openocd/scripts/
    install -m 0755 ${UNPACKDIR}/targets/${MACHINE}.cfg ${D}/${datadir}/openocd/scripts/target.cfg
}
