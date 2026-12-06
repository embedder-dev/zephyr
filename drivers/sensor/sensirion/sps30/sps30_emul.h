/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_DRIVERS_SENSOR_SENSIRION_SPS30_SPS30_EMUL_H_
#define ZEPHYR_DRIVERS_SENSOR_SENSIRION_SPS30_SPS30_EMUL_H_

#include <stdbool.h>
#include <stdint.h>

#include <zephyr/drivers/emul.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Set the measurement words returned by Read Measured Values.
 *
 * @param target SPS30 emulator instance.
 * @param values 10 words in transmission order.
 */
void sps30_emul_set_values(const struct emul *target, const uint16_t values[10]);

/**
 * @brief Set the data-ready flag.
 *
 * @param target SPS30 emulator instance.
 * @param ready Flag value.
 */
void sps30_emul_set_data_ready(const struct emul *target, bool ready);

/**
 * @brief Corrupt the CRC of the first word of every response.
 *
 * @param target SPS30 emulator instance.
 * @param corrupt true to corrupt, false for correct CRCs.
 */
void sps30_emul_set_corrupt_crc(const struct emul *target, bool corrupt);

/**
 * @brief Get the output format of the running measurement.
 *
 * @param target SPS30 emulator instance.
 *
 * @return Output format, or 0 if no measurement is running.
 */
uint8_t sps30_emul_get_format(const struct emul *target);

#ifdef __cplusplus
}
#endif

#endif /* ZEPHYR_DRIVERS_SENSOR_SENSIRION_SPS30_SPS30_EMUL_H_ */
