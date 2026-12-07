/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#include <errno.h>

#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/sensor_clock.h>
#include <zephyr/logging/log.h>
#include <zephyr/rtio/rtio.h>

#include "sps30.h"

LOG_MODULE_DECLARE(SPS30, CONFIG_SENSOR_LOG_LEVEL);

void sps30_submit(const struct device *dev, struct rtio_iodev_sqe *iodev_sqe)
{
	const struct sensor_read_config *cfg = iodev_sqe->sqe.iodev->data;
	struct sps30_encoded_data *edata;
	uint32_t buf_len = sizeof(*edata);
	uint64_t cycles;
	uint8_t *buf;
	int ret;

	if (cfg->is_streaming) {
		rtio_iodev_sqe_err(iodev_sqe, -ENOTSUP);
		return;
	}

	for (size_t i = 0; i < cfg->count; i++) {
		if ((cfg->channels[i].chan_type != SENSOR_CHAN_ALL) &&
		    (sps30_chan_to_value(cfg->channels[i].chan_type) < 0)) {
			rtio_iodev_sqe_err(iodev_sqe, -ENOTSUP);
			return;
		}
	}

	ret = rtio_sqe_rx_buf(iodev_sqe, buf_len, buf_len, &buf, &buf_len);
	if (ret != 0) {
		LOG_ERR("Failed to get a read buffer of size %u bytes", buf_len);
		rtio_iodev_sqe_err(iodev_sqe, ret);
		return;
	}

	edata = (struct sps30_encoded_data *)buf;

	ret = sensor_clock_get_cycles(&cycles);
	if (ret != 0) {
		rtio_iodev_sqe_err(iodev_sqe, ret);
		return;
	}
	edata->timestamp = sensor_clock_cycles_to_ns(cycles);

	/* The sensor measures continuously; reading needs no conversion delay */
	ret = sps30_read_values(dev, edata->values);
	if (ret != 0) {
		rtio_iodev_sqe_err(iodev_sqe, ret);
		return;
	}

	rtio_iodev_sqe_ok(iodev_sqe, 0);
}
