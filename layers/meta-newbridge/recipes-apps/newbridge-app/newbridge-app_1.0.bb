SUMMARY = "NewBridge Industrial Gateway C/C++ Application"
DESCRIPTION = "Reads BME280 sensor via I2C and publishes data via MQTT using Paho."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

DEPENDS = "paho-mqtt-c"

SRC_URI = "file://newbridge.c \
           file://Makefile \
           file://newbridge-init"

S = "${WORKDIR}"

inherit update-rc.d

INITSCRIPT_NAME = "newbridge-init"
INITSCRIPT_PARAMS = "defaults 99"

do_compile() {
    oe_runmake
}

do_install() {
    install -d ${D}${bindir}
    install -m 0755 newbridge ${D}${bindir}/

    install -d ${D}${sysconfdir}/init.d
    install -m 0755 ${WORKDIR}/newbridge-init ${D}${sysconfdir}/init.d/newbridge-init
}

FILES:${PN} += "${bindir}/newbridge ${sysconfdir}/init.d/newbridge-init"
