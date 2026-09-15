#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <MQTTClient.h>

#define I2C_BUS "/dev/i2c-1"
#define BME280_ADDR 0x76

#define TOPIC "factory/gateway/bme280"
#define QOS 1
#define TIMEOUT 10000L

// BME280 Calibration Data
typedef struct {
    uint16_t dig_T1;
    int16_t  dig_T2;
    int16_t  dig_T3;

    uint16_t dig_P1;
    int16_t  dig_P2;
    int16_t  dig_P3;
    int16_t  dig_P4;
    int16_t  dig_P5;
    int16_t  dig_P6;
    int16_t  dig_P7;
    int16_t  dig_P8;
    int16_t  dig_P9;

    uint8_t  dig_H1;
    int16_t  dig_H2;
    uint8_t  dig_H3;
    int16_t  dig_H4;
    int16_t  dig_H5;
    int8_t   dig_H6;
} bme280_calib_data;

static bme280_calib_data calib;
static int32_t t_fine;

static int read_registers(int fd, uint8_t reg, uint8_t *buf, size_t len) {
    if (write(fd, &reg, 1) != 1) return -1;
    if (read(fd, buf, len) != (ssize_t)len) return -1;
    return 0;
}

static int write_register(int fd, uint8_t reg, uint8_t val) {
    uint8_t buf[2] = {reg, val};
    return (write(fd, buf, 2) == 2) ? 0 : -1;
}

static int read_calibration_data(int fd) {
    uint8_t calib1[26];
    uint8_t calib2[7];

    // Read Temp and Pressure calibration data (0x88 to 0xA1)
    if (read_registers(fd, 0x88, calib1, 26) < 0) return -1;
    
    // Read Humidity calibration data (0xE1 to 0xE7)
    if (read_registers(fd, 0xE1, calib2, 7) < 0) return -1;

    calib.dig_T1 = (uint16_t)(calib1[1] << 8 | calib1[0]);
    calib.dig_T2 = (int16_t)(calib1[3] << 8 | calib1[2]);
    calib.dig_T3 = (int16_t)(calib1[5] << 8 | calib1[4]);

    calib.dig_P1 = (uint16_t)(calib1[7] << 8 | calib1[6]);
    calib.dig_P2 = (int16_t)(calib1[9] << 8 | calib1[8]);
    calib.dig_P3 = (int16_t)(calib1[11] << 8 | calib1[10]);
    calib.dig_P4 = (int16_t)(calib1[13] << 8 | calib1[12]);
    calib.dig_P5 = (int16_t)(calib1[15] << 8 | calib1[14]);
    calib.dig_P6 = (int16_t)(calib1[17] << 8 | calib1[16]);
    calib.dig_P7 = (int16_t)(calib1[19] << 8 | calib1[18]);
    calib.dig_P8 = (int16_t)(calib1[21] << 8 | calib1[20]);
    calib.dig_P9 = (int16_t)(calib1[23] << 8 | calib1[22]);

    calib.dig_H1 = calib1[25]; // Register 0xA1
    calib.dig_H2 = (int16_t)(calib2[1] << 8 | calib2[0]);
    calib.dig_H3 = calib2[2];
    calib.dig_H4 = (int16_t)((calib2[3] << 4) | (calib2[4] & 0x0F));
    calib.dig_H5 = (int16_t)((calib2[5] << 4) | (calib2[4] >> 4));
    calib.dig_H6 = (int8_t)calib2[6];

    return 0;
}

static double compensate_temp(int32_t adc_T) {
    double var1, var2, T;
    var1 = (((double)adc_T) / 16384.0 - ((double)calib.dig_T1) / 1024.0) * ((double)calib.dig_T2);
    var2 = ((((double)adc_T) / 131072.0 - ((double)calib.dig_T1) / 8192.0) *
            (((double)adc_T) / 131072.0 - ((double)calib.dig_T1) / 8192.0)) * ((double)calib.dig_T3);
    t_fine = (int32_t)(var1 + var2);
    T = (var1 + var2) / 5120.0;
    return T;
}

static double compensate_pressure(int32_t adc_P) {
    double var1, var2, p;
    var1 = ((double)t_fine / 2.0) - 64000.0;
    var2 = var1 * var1 * ((double)calib.dig_P6) / 32768.0;
    var2 = var2 + var1 * ((double)calib.dig_P5) * 2.0;
    var2 = (var2 / 4.0) + (((double)calib.dig_P4) * 65536.0);
    var1 = (((double)calib.dig_P3) * var1 * var1 / 524288.0 + ((double)calib.dig_P2) * var1) / 524288.0;
    var1 = (1.0 + var1 / 32768.0) * ((double)calib.dig_P1);

    if (var1 == 0.0) return 0; // avoid division by zero

    p = 1048576.0 - (double)adc_P;
    p = (p - (var2 / 4096.0)) * 6250.0 / var1;
    var1 = ((double)calib.dig_P9) * p * p / 2147483648.0;
    var2 = p * ((double)calib.dig_P8) / 32768.0;
    p = p + (var1 + var2 + ((double)calib.dig_P7)) / 16.0;
    return p / 100.0; // Return in hPa
}

static double compensate_humidity(int32_t adc_H) {
    double var_H;
    var_H = (((double)t_fine) - 76800.0);
    var_H = (adc_H - (((double)calib.dig_H4) * 64.0 + ((double)calib.dig_H5) / 16384.0 * var_H)) *
            (((double)calib.dig_H2) / 65536.0 * (1.0 + ((double)calib.dig_H6) / 67108864.0 * var_H *
            (1.0 + ((double)calib.dig_H3) / 67108864.0 * var_H)));
    var_H = var_H * (1.0 - ((double)calib.dig_H1) * var_H / 524288.0);
    
    if (var_H > 100.0) var_H = 100.0;
    else if (var_H < 0.0) var_H = 0.0;
    
    return var_H;
}

int main(int argc, char *argv[]) {
    const char *address = (argc > 1) ? argv[1] : "tcp://localhost:1883";
    int fd;

    if ((fd = open(I2C_BUS, O_RDWR)) < 0) {
        perror("Failed to open I2C bus");
        return 1;
    }

    if (ioctl(fd, I2C_SLAVE, BME280_ADDR) < 0) {
        perror("Failed to acquire bus access and/or talk to slave");
        close(fd);
        return 1;
    }

    // Verify Chip ID (0x58 for BME280)
    uint8_t chip_id;
    if (read_registers(fd, 0xD0, &chip_id, 1) < 0 || chip_id != 0x58) {
        fprintf(stderr, "Device identification failure. Got ID: 0x%02X\n", chip_id);
        close(fd);
        return 1;
    }

    if (read_calibration_data(fd) < 0) {
        fprintf(stderr, "Failed to read BME280 calibration data\n");
        close(fd);
        return 1;
    }

    // MANDATORY CRITICAL ORDER FOR BME280:
    // 1. Write ctrl_hum (0xF2) FIRST
    if (write_register(fd, 0xF2, 0x01) < 0) { // Humidity oversampling x1
        perror("Failed to write ctrl_hum");
        close(fd);
        return 1;
    }

    // 2. Write ctrl_meas (0xF4) SECOND (Triggers ctrl_hum application)
    if (write_register(fd, 0xF4, 0x27) < 0) { // Temp/Press oversampling x1, Normal Mode
        perror("Failed to write ctrl_meas");
        close(fd);
        return 1;
    }

    printf("Successfully connected and initialized sensor on %s (0x%02X, ID: 0x%02X).\n", I2C_BUS, BME280_ADDR, chip_id);

    MQTTClient client;
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    MQTTClient_create(&client, address, "NewBridgePublisher", MQTTCLIENT_PERSISTENCE_NONE, NULL);

    conn_opts.keepAliveInterval = 20;
    conn_opts.cleansession = 1;

    if (MQTTClient_connect(client, &conn_opts) != MQTTCLIENT_SUCCESS) {
        fprintf(stderr, "Failed to connect to MQTT broker at %s\n", address);
        close(fd);
        return 1;
    }

    while (1) {
        uint8_t raw_data[8];
        // Read 8 consecutive bytes starting from 0xF7 (Press, Temp, Hum)
        if (read_registers(fd, 0xF7, raw_data, 8) == 0) {
            int32_t adc_P = (int32_t)(((uint32_t)raw_data[0] << 12) | ((uint32_t)raw_data[1] << 4) | ((uint32_t)raw_data[2] >> 4));
            int32_t adc_T = (int32_t)(((uint32_t)raw_data[3] << 12) | ((uint32_t)raw_data[4] << 4) | ((uint32_t)raw_data[5] >> 4));
            int32_t adc_H = (int32_t)(((uint32_t)raw_data[6] << 8) | (uint32_t)raw_data[7]);

            double temp = compensate_temp(adc_T);
            double press = compensate_pressure(adc_P);
            double hum = compensate_humidity(adc_H);

            printf("[SENSOR READ] Temp: %.2f C | Hum: %.2f %% | Press: %.2f hPa\n", temp, hum, press);

            char payload[128];
            snprintf(payload, sizeof(payload), "{\"temperature\": %.2f, \"humidity\": %.2f, \"pressure\": %.2f}", temp, hum, press);

            MQTTClient_message pubmsg = MQTTClient_message_initializer;
            pubmsg.payload = payload;
            pubmsg.payloadlen = (int)strlen(payload);
            pubmsg.qos = QOS;
            pubmsg.retained = 0;
            
            MQTTClient_deliveryToken token;
            MQTTClient_publishMessage(client, TOPIC, &pubmsg, &token);
            MQTTClient_waitForCompletion(client, token, TIMEOUT);
            printf("Message published: %s\n", payload);
        } else {
            fprintf(stderr, "Error reading telemetry registers from sensor.\n");
        }

        // Updated tick rate: 1 second sampling frequency
        sleep(1);
    }

    MQTTClient_disconnect(client, 10000);
    MQTTClient_destroy(&client);
    close(fd);
    return 0;
}
