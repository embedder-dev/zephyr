/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_DRIVERS_SENSOR_SENSIRION_SPS30_SPS30_H_
#define ZEPHYR_DRIVERS_SENSOR_SENSIRION_SPS30_SPS30_H_

#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/sensor/sps30.h>
#include <zephyr/sys/util.h>

#define SPS30_PTR_START_MEASUREMENT 0x0010U
#define SPS30_PTR_READ_DATA_READY   0x0202U
#define SPS30_PTR_READ_VALUES       0x0300U
#define SPS30_PTR_READ_VERSION      0xD100U
#define SPS30_PTR_RESET             0xD304U

/* Output format for unsigned 16-bit integers, firmware 2.0 or later */
#define SPS30_FORMAT_UINT16 0x05U
#define SPS30_MIN_FW_MAJOR  2U

#define SPS30_START_MEASUREMENT_MS 20U
#define SPS30_RESET_MS             100U

#define SPS30_CRC_POLY 0x31U
#define SPS30_CRC_INIT 0xFFU

/* Each 16-bit word on the bus is followed by a CRC byte */
#define SPS30_WORD_LEN 3U

/* Words of the integer measurement output, in transmission order */
enum sps30_value {
	SPS30_MC_1_0,
	SPS30_MC_2_5,
	SPS30_MC_4_0,
	SPS30_MC_10,
	SPS30_NC_0_5,
	SPS30_NC_1_0,
	SPS30_NC_2_5,
	SPS30_NC_4_0,
	SPS30_NC_10,
	SPS30_TYPICAL_SIZE_NM,
	SPS30_NUM_VALUES,
};

struct sps30_config {
	struct i2c_dt_spec i2c;
};

#ifdef CONFIG_SENSOR_ASYNC_API
struct sps30_encoded_data {
	uint64_t timestamp;
	uint16_t values[SPS30_NUM_VALUES];
};
#endif

struct sps30_data {
	uint16_t values[SPS30_NUM_VALUES];
	bool valid;
	/* Set once the first measurement completed after starting */
	bool first_ready;
};

/* Map a channel to its measurement word, or return -ENOTSUP */
static inline int sps30_chan_to_value(enum sensor_channel chan)
{
	switch ((int)chan) {
	case SENSOR_CHAN_PM_1_0:
		return SPS30_MC_1_0;
	case SENSOR_CHAN_PM_2_5:
		return SPS30_MC_2_5;
	case SENSOR_CHAN_SPS30_PM_4_0:
		return SPS30_MC_4_0;
	case SENSOR_CHAN_PM_10:
		return SPS30_MC_10;
	case SENSOR_CHAN_SPS30_NC_0_5:
		return SPS30_NC_0_5;
	case SENSOR_CHAN_SPS30_NC_1_0:
		return SPS30_NC_1_0;
	case SENSOR_CHAN_SPS30_NC_2_5:
		return SPS30_NC_2_5;
	case SENSOR_CHAN_SPS30_NC_4_0:
		return SPS30_NC_4_0;
	case SENSOR_CHAN_SPS30_NC_10:
		return SPS30_NC_10;
	case SENSOR_CHAN_SPS30_TYPICAL_PARTICLE_SIZE:
		return SPS30_TYPICAL_SIZE_NM;
	default:
		return -ENOTSUP;
	}
}

uint8_t sps30_crc(const uint8_t *data);
int sps30_read_values(const struct device *dev, uint16_t *values);

#ifdef CONFIG_SENSOR_ASYNC_API
void sps30_submit(const struct device *dev, struct rtio_iodev_sqe *iodev_sqe);
int sps30_get_decoder(const struct device *dev, const struct sensor_decoder_api **decoder);
#endif

#endif /* ZEPHYR_DRIVERS_SENSOR_SENSIRION_SPS30_SPS30_H_ */
