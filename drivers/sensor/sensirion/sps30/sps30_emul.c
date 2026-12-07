/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT sensirion_sps30

#include <errno.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/drivers/emul.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/i2c_emul.h>
#include <zephyr/sys/byteorder.h>

#include "sps30.h"
#include "sps30_emul.h"

/* Firmware version 2.2 */
#define SPS30_EMUL_VERSION 0x0202U

struct sps30_emul_data {
	uint16_t values[SPS30_NUM_VALUES];
	uint16_t pointer;
	uint8_t format;
	bool data_ready;
	bool corrupt_crc;
};

void sps30_emul_set_values(const struct emul *target, const uint16_t values[10])
{
	struct sps30_emul_data *data = target->data;

	memcpy(data->values, values, sizeof(data->values));
}

void sps30_emul_set_data_ready(const struct emul *target, bool ready)
{
	struct sps30_emul_data *data = target->data;

	data->data_ready = ready;
}

void sps30_emul_set_corrupt_crc(const struct emul *target, bool corrupt)
{
	struct sps30_emul_data *data = target->data;

	data->corrupt_crc = corrupt;
}

uint8_t sps30_emul_get_format(const struct emul *target)
{
	struct sps30_emul_data *data = target->data;

	return data->format;
}

static int sps30_emul_write(struct sps30_emul_data *data, const uint8_t *buf, uint32_t len)
{
	if (len < 2U) {
		return -EIO;
	}

	data->pointer = sys_get_be16(buf);

	switch (data->pointer) {
	case SPS30_PTR_START_MEASUREMENT:
		if ((len != 2U + SPS30_WORD_LEN) || (sps30_crc(&buf[2]) != buf[4]) ||
		    ((buf[2] != 0x03U) && (buf[2] != SPS30_FORMAT_UINT16))) {
			return -EIO;
		}
		data->format = buf[2];
		return 0;
	case SPS30_PTR_RESET:
		data->format = 0U;
		data->data_ready = false;
		return 0;
	case SPS30_PTR_READ_DATA_READY:
	case SPS30_PTR_READ_VALUES:
	case SPS30_PTR_READ_VERSION:
		return (len == 2U) ? 0 : -EIO;
	default:
		return -EIO;
	}
}

static int sps30_emul_read(struct sps30_emul_data *data, uint8_t *buf, uint32_t len)
{
	uint16_t words[SPS30_NUM_VALUES];
	size_t num_words;

	switch (data->pointer) {
	case SPS30_PTR_READ_DATA_READY:
		words[0] = data->data_ready ? 1U : 0U;
		num_words = 1U;
		break;
	case SPS30_PTR_READ_VERSION:
		words[0] = SPS30_EMUL_VERSION;
		num_words = 1U;
		break;
	case SPS30_PTR_READ_VALUES:
		if (data->format != SPS30_FORMAT_UINT16) {
			return -EIO;
		}
		memcpy(words, data->values, sizeof(words));
		num_words = SPS30_NUM_VALUES;
		data->data_ready = false;
		break;
	default:
		return -EIO;
	}

	if (len > num_words * SPS30_WORD_LEN) {
		return -EIO;
	}

	for (size_t i = 0; i < len / SPS30_WORD_LEN; i++) {
		uint8_t *word = &buf[i * SPS30_WORD_LEN];

		sys_put_be16(words[i], word);
		word[2] = sps30_crc(word);
	}

	if (data->corrupt_crc && (len >= SPS30_WORD_LEN)) {
		buf[2] ^= 0x01U;
	}

	return 0;
}

static int sps30_emul_transfer(const struct emul *target, struct i2c_msg *msgs, int num_msgs,
			       int addr)
{
	struct sps30_emul_data *data = target->data;

	ARG_UNUSED(addr);

	/* The pointer is set by a write; data is read in a separate transfer */
	if (num_msgs != 1) {
		return -EIO;
	}

	if ((msgs[0].flags & I2C_MSG_READ) != 0U) {
		return sps30_emul_read(data, msgs[0].buf, msgs[0].len);
	}

	return sps30_emul_write(data, msgs[0].buf, msgs[0].len);
}

static int sps30_emul_init(const struct emul *target, const struct device *parent)
{
	struct sps30_emul_data *data = target->data;

	ARG_UNUSED(parent);

	memset(data, 0, sizeof(*data));

	return 0;
}

static const struct i2c_emul_api sps30_emul_api_i2c = {
	.transfer = sps30_emul_transfer,
};

#define SPS30_EMUL_DEFINE(inst)                                                                    \
	static struct sps30_emul_data sps30_emul_data_##inst;                                      \
	EMUL_DT_INST_DEFINE(inst, sps30_emul_init, &sps30_emul_data_##inst, NULL,                  \
			    &sps30_emul_api_i2c, NULL);

DT_INST_FOREACH_STATUS_OKAY(SPS30_EMUL_DEFINE)
