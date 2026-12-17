python __anonymous() {
    verity_image = d.getVar('DM_VERITY_IMAGE')
    verity_type = d.getVar('DM_VERITY_IMAGE_TYPE')

    if verity_image and verity_type:
        dep = ' %s:do_image_%s' % (verity_image, verity_type.replace('-', '_'))
        d.appendVarFlag('do_image', 'depends', dep)
}

# Ensure dm-verity.env is updated also when rebuilding DM_VERITY_IMAGE
do_image[nostamp] = "1"

deploy_verity_hash() {
    if [ -n "${DM_VERITY_IMAGE}" ] && [ -n "${DM_VERITY_IMAGE_TYPE}" ]; then
        install -D -m 0644 \
            ${STAGING_VERITY_DIR}/${DM_VERITY_IMAGE}.${DM_VERITY_IMAGE_TYPE}.verity.env \
            ${IMAGE_ROOTFS}${datadir}/misc/dm-verity.env
    fi
}
IMAGE_PREPROCESS_COMMAND += "deploy_verity_hash;"

BAD_RECOMMENDATIONS += " \
    busybox-udhcpc \
    openssl-conf \
    openssl-ossl-module-legacy \
    lvm2 \
    lvm2-scripts \
    bash \
    ncurses-terminfo-base \
"

remove_unneeded_initramfs_files() {
    rm -f ${IMAGE_ROOTFS}${base_sbindir}/dmsetup
    rm -f ${IMAGE_ROOTFS}${libdir}/libnsl.so.*
    rm -f ${IMAGE_ROOTFS}${libdir}/libresolv.so.*
    rm -f ${IMAGE_ROOTFS}${libdir}/libutil.so.*
    rm -f ${IMAGE_ROOTFS}${libdir}/libBrokenLocale.so.*
}
ROOTFS_POSTPROCESS_COMMAND += "remove_unneeded_initramfs_files;"
