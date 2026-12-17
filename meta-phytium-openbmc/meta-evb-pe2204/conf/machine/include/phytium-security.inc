TPCM_IMAGE ?= "tpcm.bin"
IMAGE_CLASSES += "${@"image_types_phytium_tpcm" if d.getVar("TPCM_IMAGE") else ""}"
IMAGE_CLASSES += "ourbmc-dm-verity"
