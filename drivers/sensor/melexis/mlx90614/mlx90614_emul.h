/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_DRIVERS_SENSOR_MELEXIS_MLX90614_MLX90614_EMUL_H_
#define ZEPHYR_DRIVERS_SENSOR_MELEXIS_MLX90614_MLX90614_EMUL_H_

#include <stdbool.h>
#include <stdint.h>

#include <zephyr/drivers/emul.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MLX90614_EMUL_RAM_AMBIENT 0x06U
#define MLX90614_EMUL_RAM_OBJECT  0x07U

/**
 * @brief Set a raw RAM word returned for the specified MLX90614 command.
 *
 * @param target MLX90614 emulator instance.
 * @param command RAM command, either MLX90614_EMUL_RAM_AMBIENT or
 *                MLX90614_EMUL_RAM_OBJECT.
 * @param raw Raw 16-bit RAM word.
 *
 * @retval 0 Raw word was set.
 * @retval -EINVAL Emulator is NULL or command is unsupported.
 */
int mlx90614_emul_set_raw_word(const struct emul *target, uint8_t command, uint16_t raw);

/**
 * @brief Enable or disable corruption of the PEC byte returned by the emulator.
 *
 * @param target MLX90614 emulator instance.
 * @param corrupt true to corrupt the PEC byte, false to return the correct PEC.
 *
 * @retval 0 PEC corruption setting was updated.
 * @retval -EINVAL Emulator is NULL.
 */
int mlx90614_emul_set_pec_corrupt(const struct emul *target, bool corrupt);

/**
 * @brief Reset emulator RAM words and PEC corruption state.
 *
 * @param target MLX90614 emulator instance.
 *
 * @retval 0 Emulator state was reset.
 * @retval -EINVAL Emulator is NULL.
 */
int mlx90614_emul_reset(const struct emul *target);

#ifdef __cplusplus
}
#endif

#endif /* ZEPHYR_DRIVERS_SENSOR_MELEXIS_MLX90614_MLX90614_EMUL_H_ */
