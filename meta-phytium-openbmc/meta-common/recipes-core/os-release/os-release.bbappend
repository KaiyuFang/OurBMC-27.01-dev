# When adding additional names to MACHINEOVRIDES, retrieve and add them to the image.
def get_feature(d):
    import re

    try:
        overrides = d.getVar('MACHINEOVERRIDES', True).split(':')
        result = ""
        regex = r'(tx[0-9]+[-0-9a-zA-Z]+)?(ldx64)?(tg64)?(tpcm)?(ddr1g)?'
        for item in overrides:
            match = re.match(regex, item)
            if match.group():
                if len(result) == 0:
                    result = item
                else:
                    result += ":" + item

        if result is not None:
            return result
    except Exception as e:
        bb.warn("Unexpected exception from match call: %s" % e)
        pass

BUILD_TARGET_FEATURE = "${@get_feature(d)}"

CPE_NAME = "cpe:/o:openembedded:${CPE_DISTRO}:${BUILD_TARGET_FEATURE}:${VERSION_ID}"
