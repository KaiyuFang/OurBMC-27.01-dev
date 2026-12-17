# Copyright (c) 2026
#
# SPDX-License-Identifier: Apache-2.0

# Phytium boards boot from a "PBF" blob (SoC ROM init, DDR training and ARM
# trusted firmware, provided as a binary by Phytium) with U-Boot appended at a
# fixed offset.  Deploy the two merged as u-boot-phytium.bin and make it the
# image the flash layout uses, exactly as the OurBMC community layer does.

PBF_NAME ?= "pbf-${MACHINE}.bin"
PBF_SIZE_KIB ?= "1536"

SRC_URI += "file://${PBF_NAME}"

PHYTIUM_UBOOT ?= "u-boot-phytium.bin"

do_deploy:append() {
	cd ${DEPLOYDIR}
	dd if=${UNPACKDIR}/${PBF_NAME} of=${PHYTIUM_UBOOT} bs=1K conv=notrunc
	dd if=${UBOOT_BINARY} of=${PHYTIUM_UBOOT} bs=1K seek=${PBF_SIZE_KIB} conv=notrunc
	ln -sf ${PHYTIUM_UBOOT} ${UBOOT_BINARY}
}
