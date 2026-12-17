FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = "\
                  file://0001-rebase-0002-userFailedAttempts-0005-hostconsole.patch \
                  file://0002-rebase-restore-isLdapUser-param-on-getUserInfo.patch \
                  file://0003-rebase-restore-passwordExpirationDays-on-createUser.patch \
"
