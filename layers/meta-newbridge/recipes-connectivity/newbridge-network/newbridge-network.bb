SUMMARY = "Automated Wireless DHCP Network Initialization Script"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
    file://newbridge-network \
    file://wpa_supplicant.conf \
"

S = "${WORKDIR}"

inherit update-rc.d

INITSCRIPT_NAME = "newbridge-network"
INITSCRIPT_PARAMS = "defaults 99"

PR = "r2"

do_install() {
    install -d ${D}${sysconfdir}/init.d
    install -m 0755 ${WORKDIR}/newbridge-network ${D}${sysconfdir}/init.d/newbridge-network

    install -d ${D}${sysconfdir}/wpa_supplicant
    install -m 0600 ${WORKDIR}/wpa_supplicant.conf ${D}${sysconfdir}/wpa_supplicant/wpa_supplicant.conf
}

FILES:${PN} += " \
    ${sysconfdir}/init.d/newbridge-network \
    ${sysconfdir}/wpa_supplicant/wpa_supplicant.conf \
"
