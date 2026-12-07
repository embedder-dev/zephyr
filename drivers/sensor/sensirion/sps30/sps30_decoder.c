/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT sensirion_sps30

#include <errno.h>

#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/util.h>

#include "sps30.h"

/* Concentrations are 16-bit integers, which fit in 2^16 */
#define SPS30_SHIFT_CONCENTRATION 16
/* The typical particle size is at most 65.535 um, which fits in 2^7 */
#define SPS30_SHIFT_SIZE          7

static int sps30_decoder_get_frame_count(const uint8_t *buffer, struct sensor_chan_spec chan_spec,
					 uint16_t *frame_count)
{
	ARG_UNUSED(buffer);

	if ((chan_spec.chan_idx != 0U) || (sps30_chan_to_value(chan_spec.chan_type) < 0)) {
		return -ENOTSUP;
	}

	/* No FIFO: one frame per read */
	*frame_count = 1U;

	return 0;
}

static int sps30_decoder_get_size_info(struct sensor_chan_spec chan_spec, size_t *base_size,
				       size_t *frame_size)
{
	if (sps30_chan_to_value(chan_spec.chan_type) < 0) {
		return -ENOTSUP;
	}

	*base_size = sizeof(struct sensor_q31_data);
	*frame_size = sizeof(struct sensor_q31_sample_data);

	return 0;
}

static int sps30_decoder_decode(const uint8_t *buffer, struct sensor_chan_spec chan_spec,
				uint32_t *fit, uint16_t max_count, void *data_out)
{
	const struct sps30_encoded_data *edata = (const struct sps30_encoded_data *)buffer;
	struct sensor_q31_data *out = data_out;
	int idx = sps30_chan_to_value(chan_spec.chan_type);

	if ((idx < 0) || (chan_spec.chan_idx != 0U)) {
		return -ENOTSUP;
	}

	if ((*fit != 0U) || (max_count == 0U)) {
		return 0;
	}

	if (idx == SPS30_TYPICAL_SIZE_NM) {
		/* nm to um: value * 2^(31 - shift) / 1000 */
		out->shift = SPS30_SHIFT_SIZE;
		out->readings[0].value =
			(q31_t)(((int64_t)edata->values[idx] << (31 - SPS30_SHIFT_SIZE)) / 1000);
	} else {
		out->shift = SPS30_SHIFT_CONCENTRATION;
		out->readings[0].value = (q31_t)edata->values[idx]
					 << (31 - SPS30_SHIFT_CONCENTRATION);
	}

	out->header.base_timestamp_ns = edata->timestamp;
	out->header.reading_count = 1U;
	out->readings[0].timestamp_delta = 0U;

	*fit = 1U;

	return 1;
}

SENSOR_DECODER_API_DT_DEFINE() = {
	.get_frame_count = sps30_decoder_get_frame_count,
	.get_size_info = sps30_decoder_get_size_info,
	.decode = sps30_decoder_decode,
};

int sps30_get_decoder(const struct device *dev, const struct sensor_decoder_api **decoder)
{
	ARG_UNUSED(dev);

	*decoder = &SENSOR_DECODER_NAME();

	return 0;
}
