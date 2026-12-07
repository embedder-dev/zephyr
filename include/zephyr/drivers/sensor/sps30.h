/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Extended public API for the Sensirion SPS30 sensor
 * @ingroup sps30_interface
 */

#ifndef ZEPHYR_INCLUDE_DRIVERS_SENSOR_SPS30_H_
#define ZEPHYR_INCLUDE_DRIVERS_SENSOR_SPS30_H_

#include <zephyr/drivers/sensor.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Sensirion SPS30 particulate matter sensor
 * @defgroup sps30_interface SPS30
 * @ingroup sensor_interface_ext_sensirion
 * @{
 */

/**
 * @brief Custom sensor channels for the SPS30
 *
 * The number concentrations count particles from 0.3 um up to the given size,
 * per cm^3. This differs from the SENSOR_CHAN_PM_*_COUNT channels, which count
 * particles of at least the given size per 0.1 liter.
 */
enum sensor_channel_sps30 {
	/** PM4.0 mass concentration, in ug/m^3. */
	SENSOR_CHAN_SPS30_PM_4_0 = SENSOR_CHAN_PRIV_START,
	/** Number concentration of particles from 0.3 to 0.5 um, in #/cm^3. */
	SENSOR_CHAN_SPS30_NC_0_5,
	/** Number concentration of particles from 0.3 to 1.0 um, in #/cm^3. */
	SENSOR_CHAN_SPS30_NC_1_0,
	/** Number concentration of particles from 0.3 to 2.5 um, in #/cm^3. */
	SENSOR_CHAN_SPS30_NC_2_5,
	/** Number concentration of particles from 0.3 to 4.0 um, in #/cm^3. */
	SENSOR_CHAN_SPS30_NC_4_0,
	/** Number concentration of particles from 0.3 to 10 um, in #/cm^3. */
	SENSOR_CHAN_SPS30_NC_10,
	/** Typical particle size, in um. */
	SENSOR_CHAN_SPS30_TYPICAL_PARTICLE_SIZE,
};

/**
 * @}
 */

#ifdef __cplusplus
}
#endif

#endif /* ZEPHYR_INCLUDE_DRIVERS_SENSOR_SPS30_H_ */
