/**
 * @file aht30_driver_test.c
 * @brief UART-based harness that periodically reads the AHT30 sensor and
 *        outputs the measurements for manual verification.
 *
 * The helper keeps track of initialization status, schedules reads at a fixed
 * cadence and prints the temperature/humidity values via `huart2`. When the
 * driver reports repeated failures the harness tries to recover the part so
 * that long-running tests can continue without manual intervention.
 */
#include "aht30_driver_test.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aht30_driver_ports.h"
#include "usart.h"

#define AHT30_TEST_INTERVAL_MS (1000U)

extern UART_HandleTypeDef huart2;

/** Persistent driver context bound to the BSP port functions. */
static aht30_context_t g_aht30_ctx;
/** Tracks whether aht30_init succeeded so that reads only run when ready. */
static bool g_aht30_ready = false;
/** Timestamp of the most recent measurement, used for throttling. */
static uint32_t g_last_sample_ms = 0U;
/** Consecutive failure counter that decides when to attempt recovery. */
static uint32_t g_consecutive_failures = 0U;

/**
 * @brief Write a buffer over USART2 in blocking mode.
 *
 * @param buffer Pointer to the data that should be transmitted.
 * @param length Length of @p buffer in bytes. Zero bytes are ignored.
 */
static void aht30_test_uart_write(const char *buffer, uint16_t length)
{
    if ((buffer == NULL) || (length == 0U))
    {
        return;
    }

    HAL_UART_Transmit(&huart2, (uint8_t *)buffer, length, 100U);
}

/**
 * @brief Format a printf-style message and append CR/LF before sending to UART.
 *
 * @param fmt Format string compatible with @c vsnprintf.
 * @param ... Additional arguments consumed by @p fmt.
 */
static void aht30_test_log_line(const char *fmt, ...)
{
    char buffer[160];
    va_list args;
    va_start(args, fmt);
    const int count = vsnprintf(buffer, sizeof(buffer) - 2U, fmt, args);
    va_end(args);

    if (count < 0)
    {
        return;
    }

    size_t len = (size_t)count;
    if (len > (sizeof(buffer) - 3U))
    {
        len = sizeof(buffer) - 3U;
    }

    buffer[len++] = '\r';
    buffer[len++] = '\n';
    buffer[len] = '\0';

    aht30_test_uart_write(buffer, (uint16_t)len);
}

/**
 * @brief Convert the latest reading into human-friendly units and print it.
 *
 * @param measurement Pointer to the measurement populated by @ref aht30_read.
 */
static void aht30_log_measurement(const aht30_measurement_t *measurement)
{
    const int32_t temp_centi = (int32_t)(measurement->temperature_c * 100.0f);
    const int32_t hum_centi = (int32_t)(measurement->humidity_rh * 100.0f);
    const int32_t temp_int = temp_centi / 100;
    const int32_t temp_dec = (int32_t)labs((long)(temp_centi % 100));
    const int32_t hum_int = hum_centi / 100;
    const int32_t hum_dec = (int32_t)labs((long)(hum_centi % 100));

    aht30_test_log_line("AHT30 T=%ld.%02ldC RH=%ld.%02ld%% status=0x%02lX",
                        (long)temp_int,
                        (long)temp_dec,
                        (long)hum_int,
                        (long)hum_dec,
                        (long)measurement->status_byte);
}

/**
 * @brief Log the failure and attempt recovery when required.
 *
 * @param status Status code returned by @ref aht30_read.
 */
static void aht30_handle_failure(aht30_status_t status)
{
    g_consecutive_failures++;
    aht30_test_log_line("AHT30 read failed (%d)", status);

    const uint32_t recovery_threshold =
        (AHT30_DRIVER_MAX_RECOVERY_ATTEMPTS == 0U) ? 1U : AHT30_DRIVER_MAX_RECOVERY_ATTEMPTS;
    if (g_consecutive_failures >= recovery_threshold)
    {
        g_consecutive_failures = 0U;
        const aht30_status_t recover_status = aht30_recover(&g_aht30_ctx);
        if (recover_status == AHT30_STATUS_OK)
        {
            g_aht30_ready = true;
            aht30_test_log_line("AHT30 recovery success");
        }
        else
        {
            g_aht30_ready = false;
            aht30_test_log_line("AHT30 recovery failed (%d)", recover_status);
        }
    }
}

/**
 * @brief Configure the driver context and attempt to initialize the sensor.
 *
 * Call this once after the HAL and UART peripheral are ready.
 */
void aht30_driver_test_init(void)
{
    aht30_driver_context_init(&g_aht30_ctx);
    const aht30_status_t status = aht30_init(&g_aht30_ctx);
    g_aht30_ready = (status == AHT30_STATUS_OK);
    g_last_sample_ms = 0U;
    g_consecutive_failures = 0U;

    if (g_aht30_ready)
    {
        aht30_test_log_line("AHT30 init success");
    }
    else
    {
        aht30_test_log_line("AHT30 init failed (%d)", status);
    }
}

/**
 * @brief Main loop hook that throttles, reads and prints the sensor data.
 *
 * The function is safe to call as often as desired; it self-limits to
 * @ref AHT30_TEST_INTERVAL_MS between reads.
 */
void aht30_driver_test_process(void)
{
    if (!g_aht30_ready)
    {
        return;
    }

    const uint32_t now = aht30_port_get_tick_ms();
    if ((uint32_t)(now - g_last_sample_ms) < AHT30_TEST_INTERVAL_MS)
    {
        return;
    }
    g_last_sample_ms = now;

    aht30_measurement_t measurement = {0};
    const aht30_status_t status = aht30_read(&g_aht30_ctx, &measurement);
    if (status == AHT30_STATUS_OK)
    {
        g_consecutive_failures = 0U;
        aht30_log_measurement(&measurement);
    }
    else
    {
        if (status == AHT30_STATUS_NOT_INITIALIZED)
        {
            g_aht30_ready = false;
        }
        aht30_handle_failure(status);
    }
}
