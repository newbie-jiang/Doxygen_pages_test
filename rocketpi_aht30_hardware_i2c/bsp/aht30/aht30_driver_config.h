/**
 * @file aht30_driver_config.h
 * @brief Build-time configuration switches for the AHT30 driver.
 */
#ifndef BSP_AHT30_AHT30_DRIVER_CONFIG_H_
#define BSP_AHT30_AHT30_DRIVER_CONFIG_H_

/* Select between hardware I2C (0) and software/bit-banged I2C (1). */
#ifndef AHT30_DRIVER_USE_SOFT_I2C
#define AHT30_DRIVER_USE_SOFT_I2C (1)
#endif

/* Enable CRC verification on the measurement frame (disabled by default). */
#ifndef AHT30_DRIVER_ENABLE_CRC_CHECK
#define AHT30_DRIVER_ENABLE_CRC_CHECK (0)
#endif

/* Maximum time (ms) to wait for a measurement to finish before timing out. */
#ifndef AHT30_DRIVER_MEASUREMENT_TIMEOUT_MS
#define AHT30_DRIVER_MEASUREMENT_TIMEOUT_MS (120U)
#endif

/* Delay (ms) between status polls while waiting for measurements to finish. */
#ifndef AHT30_DRIVER_STATUS_POLL_DELAY_MS
#define AHT30_DRIVER_STATUS_POLL_DELAY_MS (2U)
#endif

/* Maximum recovery attempts before giving up (used by optional helpers/tests). */
#ifndef AHT30_DRIVER_MAX_RECOVERY_ATTEMPTS
#define AHT30_DRIVER_MAX_RECOVERY_ATTEMPTS (3U)
#endif

#endif /* BSP_AHT30_AHT30_DRIVER_CONFIG_H_ */
