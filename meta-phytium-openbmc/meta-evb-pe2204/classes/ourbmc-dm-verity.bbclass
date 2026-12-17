inherit dm-verity-img

DM_VERITY_IMAGE = "obmc-phosphor-image"
DM_VERITY_IMAGE_TYPE = "squashfs-xz"
DM_VERITY_IMAGE_TYPE:df-phosphor-mmc = "ext4"
DM_VERITY_SETUP_ARGS = "--hash=sm3"

verity_setup() {
    local TYPE=$1
    local OUTPUT=${IMAGE_NAME}.$TYPE
    local OUTPUT_HASH=${OUTPUT}
    local SIZE=$(stat --printf="%s" $OUTPUT)
    local HASH_OFFSET=""
    local SETUP_ARGS=""
    local SAVED_ARGS="${STAGING_VERITY_DIR}/${IMAGE_BASENAME}.$TYPE.verity.args"

    install -d ${STAGING_VERITY_DIR}

    if [ ${DM_VERITY_IMAGE_DATA_BLOCK_SIZE} -ge ${DM_VERITY_IMAGE_HASH_BLOCK_SIZE} ]; then
        align=${DM_VERITY_IMAGE_DATA_BLOCK_SIZE}
    else
        align=${DM_VERITY_IMAGE_HASH_BLOCK_SIZE}
    fi
    SIZE=$(expr \( $SIZE + $align - 1 \) / $align \* $align)

    # Assume some users may want separate hash vs. appended hash
    if [ ${DM_VERITY_SEPARATE_HASH} -eq 1 ]; then
        OUTPUT_HASH=$OUTPUT.vhash
    else
        HASH_OFFSET="--hash-offset="$SIZE
    fi

    SETUP_ARGS=" \
        ${DM_VERITY_SETUP_ARGS} \
        --data-block-size=${DM_VERITY_IMAGE_DATA_BLOCK_SIZE} \
        --hash-block-size=${DM_VERITY_IMAGE_HASH_BLOCK_SIZE} \
        $HASH_OFFSET format $OUTPUT $OUTPUT_HASH \
    "

    echo "veritysetup $SETUP_ARGS" > $SAVED_ARGS

    # Let's drop the first line of output (doesn't contain any useful info)
    # and feed the rest to another function.
    veritysetup $SETUP_ARGS | tail -n +2 | process_verity
}
