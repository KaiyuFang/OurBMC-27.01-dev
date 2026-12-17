DEPENDS += "cdrkit-native"
RDEPENDS:${PN} += "xorriso"

EXTRA_OECONF += "\
                 --disable-python \
                 --disable-ocaml \
                 --disable-rust \
                 --disable-tcl \
                 --disable-lua \
                 --disable-vddk \
"
FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"
SRC_URI:append = "\
                  file://0001-nbdkit-remove-hardcoded-quiet-for-xorriso-compatibil.patch \
"

B = "${WORKDIR}/build"
