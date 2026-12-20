/*
 * sigfox.c
 *
 *  Created on: 19 oct. 2024
 *      Author: Ludo
 */

#include "sigfox.h"

#include "analog.h"
#include "error.h"
#include "error_base.h"
#include "iwdg.h"
#include "maths.h"
#include "psfe_flags.h"
#include "pwr.h"
#include "rtc.h"
#include "td1208.h"
#include "types.h"
#include "version.h"

#ifdef PSFE_SIGFOX_MONITORING

/*** SIGFOX local macros ***/

#define SIGFOX_PERIOD_SECONDS               (5 * MATH_SECONDS_PER_MINUTE)

#define SIGFOX_UL_PAYLOAD_SIZE_STARTUP      8
#define SIGFOX_UL_PAYLOAD_SIZE_ERROR_STACK  12
#define SIGFOX_UL_PAYLOAD_SIZE_MONITORING   9

/*** SIGFOX local structures ***/

/*******************************************************************/
typedef union {
    uint8_t frame[SIGFOX_UL_PAYLOAD_SIZE_STARTUP];
    struct {
        unsigned reset_reason :8;
        unsigned major_version :8;
        unsigned minor_version :8;
        unsigned commit_index :8;
        unsigned commit_id :28;
        unsigned dirty_flag :4;
    } __attribute__((scalar_storage_order("big-endian"))) __attribute__((packed));
} SIGFOX_ul_payload_startup_t;

/*******************************************************************/
typedef union {
    uint8_t frame[SIGFOX_UL_PAYLOAD_SIZE_MONITORING];
    struct {
        unsigned output_voltage_mv :16;
        unsigned output_current_range :8;
        unsigned output_current_ua :24;
        unsigned mcu_voltage_mv :16;
        unsigned mcu_temperature_degrees :8;
    } __attribute__((scalar_storage_order("big-endian"))) __attribute__((packed));
} SIGFOX_ul_payload_monitoring_t;

/*******************************************************************/
typedef union {
    uint8_t all;
    struct {
        unsigned unused :5;
        unsigned ep_id_read :1;
        unsigned sigfox_ul_payload_startup_sent :1;
        unsigned enable :1;
    } __attribute__((scalar_storage_order("big-endian"))) __attribute__((packed));
} SIGFOX_flags_t;

/*******************************************************************/
typedef struct {
    SIGFOX_flags_t flags;
    uint32_t next_transmission_time_seconds;
    uint8_t ep_id[TD1208_SIGFOX_EP_ID_SIZE_BYTES];
} SIGFOX_context_t;

/*** SIGFOX local global variables ***/

static SIGFOX_context_t sigfox_ctx = {
    .flags.all = 0,
    .next_transmission_time_seconds = 0,
    .ep_id = { [0 ... (TD1208_SIGFOX_EP_ID_SIZE_BYTES - 1)] = 0x00 }
};

/*** SIGFOX functions ***/

/*******************************************************************/
SIGFOX_status_t SIGFOX_init(void) {
    // Local variables.
    SIGFOX_status_t status = SIGFOX_SUCCESS;
    TD1208_status_t td1208_status = TD1208_SUCCESS;
    LPTIM_status_t lptim_status = LPTIM_SUCCESS;
    // Init context.
    sigfox_ctx.next_transmission_time_seconds = 0;
    // Init TD1208.
    td1208_status = TD1208_init();
    TD1208_exit_error(SIGFOX_ERROR_BASE_TD1208);
    // Wait boot time.
    lptim_status = LPTIM_delay_milliseconds(TD1208_BOOT_DELAY_MS, LPTIM_DELAY_MODE_ACTIVE);
    LPTIM_exit_error(SIGFOX_ERROR_BASE_LPTIM);
    // Read Sigfox EP ID.
    td1208_status = TD1208_get_sigfox_ep_id(sigfox_ctx.ep_id);
    TD1208_exit_error(SIGFOX_ERROR_BASE_TD1208);
    // Update flag.
    sigfox_ctx.flags.ep_id_read = 1;
errors:
    // Reload watchdog.
    IWDG_reload();
    return status;
}

/*******************************************************************/
SIGFOX_status_t SIGFOX_de_init(void) {
    // Local variables.
    SIGFOX_status_t status = SIGFOX_SUCCESS;
    TD1208_status_t td1208_status = TD1208_SUCCESS;
    // Init TD1208.
    td1208_status = TD1208_de_init();
    TD1208_stack_error(ERROR_BASE_SIGFOX + SIGFOX_ERROR_BASE_TD1208);
    return status;
}

/*******************************************************************/
SIGFOX_status_t SIGFOX_start(void) {
    // Local variables.
    SIGFOX_status_t status = SIGFOX_SUCCESS;
    TD1208_status_t td1208_status = TD1208_SUCCESS;
    // Update local flag.
    sigfox_ctx.flags.enable = 1;
    // Send start frame.
    td1208_status = TD1208_send_bit(1);
    TD1208_exit_error(SIGFOX_ERROR_BASE_TD1208);
errors:
    // Reload watchdog.
    IWDG_reload();
    return status;
}

/*******************************************************************/
SIGFOX_status_t SIGFOX_stop(void) {
    // Local variables.
    SIGFOX_status_t status = SIGFOX_SUCCESS;
    TD1208_status_t td1208_status = TD1208_SUCCESS;
    // Update local flag.
    sigfox_ctx.flags.enable = 0;
    // Send start frame.
    td1208_status = TD1208_send_bit(0);
    TD1208_exit_error(SIGFOX_ERROR_BASE_TD1208);
errors:
    // Reload watchdog.
    IWDG_reload();
    return status;
}

/*******************************************************************/
SIGFOX_status_t SIGFOX_process(void) {
    // Local variables.
    SIGFOX_status_t status = SIGFOX_SUCCESS;
    TD1208_status_t td1208_status = TD1208_SUCCESS;
    ANALOG_status_t analog_status = ANALOG_SUCCESS;
    MATH_status_t math_status = MATH_SUCCESS;
    SIGFOX_ul_payload_startup_t sigfox_ul_payload_startup;
    SIGFOX_ul_payload_monitoring_t sigfox_ul_payload_monitoring;
    uint8_t error_stack_frame[SIGFOX_UL_PAYLOAD_SIZE_ERROR_STACK];
    int32_t output_voltage_mv = 0;
    int32_t output_current_ua = 0;
    ANALOG_output_current_range_t output_current_range = ANALOG_OUTPUT_CURRENT_RANGE_NONE;
    int32_t mcu_voltage_mv = 0;
    int32_t mcu_temperature_degrees = 0;
    uint32_t mcu_temperature_degrees_signed_magnitude = 0;
    ERROR_code_t error_code;
    uint8_t idx = 0;
    // Check period.
    if ((sigfox_ctx.flags.enable != 0) && (RTC_get_uptime_seconds() >= sigfox_ctx.next_transmission_time_seconds)) {
        // Update next transmission time.
        sigfox_ctx.next_transmission_time_seconds = (RTC_get_uptime_seconds() + SIGFOX_PERIOD_SECONDS);
        // Send startup frame is needed.
        if (sigfox_ctx.flags.sigfox_ul_payload_startup_sent == 0) {
            // Set flag.
            sigfox_ctx.flags.sigfox_ul_payload_startup_sent = 1;
            // Build startup frame.
            sigfox_ul_payload_startup.reset_reason = PWR_get_reset_flags();
            sigfox_ul_payload_startup.major_version = GIT_MAJOR_VERSION;
            sigfox_ul_payload_startup.minor_version = GIT_MINOR_VERSION;
            sigfox_ul_payload_startup.commit_index = GIT_COMMIT_INDEX;
            sigfox_ul_payload_startup.commit_id = GIT_COMMIT_ID;
            sigfox_ul_payload_startup.dirty_flag = GIT_DIRTY_FLAG;
            // Clear reset flags.
            PWR_clear_reset_flags();
            // Send startup message through Sigfox.
            td1208_status = TD1208_send_frame(sigfox_ul_payload_startup.frame, SIGFOX_UL_PAYLOAD_SIZE_STARTUP);
            TD1208_exit_error(SIGFOX_ERROR_BASE_TD1208);
            // Reload watchdog.
            IWDG_reload();
        }
        // Read analog data and measurement range.
        analog_status = ANALOG_read_channel(ANALOG_CHANNEL_OUTPUT_VOLTAGE_MV, &output_voltage_mv);
        ANALOG_exit_error(SIGFOX_ERROR_BASE_ANALOG);
        analog_status = ANALOG_read_channel(ANALOG_CHANNEL_OUTPUT_CURRENT_UA, &output_current_ua);
        ANALOG_exit_error(SIGFOX_ERROR_BASE_ANALOG);
        analog_status = ANALOG_read_channel(ANALOG_CHANNEL_MCU_VOLTAGE_MV, &mcu_voltage_mv);
        ANALOG_exit_error(SIGFOX_ERROR_BASE_ANALOG);
        analog_status = ANALOG_read_channel(ANALOG_CHANNEL_MCU_TEMPERATURE_DEGREES, &mcu_temperature_degrees);
        ANALOG_exit_error(SIGFOX_ERROR_BASE_ANALOG);
        analog_status = ANALOG_get_output_current_range(&output_current_range);
        ANALOG_exit_error(SIGFOX_ERROR_BASE_ANALOG);
        // Convert to signed magnitude
        math_status = MATH_integer_to_signed_magnitude(mcu_temperature_degrees, (MATH_U8_SIZE_BITS - 1), &mcu_temperature_degrees_signed_magnitude);
        MATH_exit_error(SIGFOX_ERROR_BASE_MATH);
        // Build monitoring frame.
        sigfox_ul_payload_monitoring.output_voltage_mv = output_voltage_mv;
        sigfox_ul_payload_monitoring.output_current_ua = output_current_ua;
        sigfox_ul_payload_monitoring.output_current_range = output_current_range;
        sigfox_ul_payload_monitoring.mcu_voltage_mv = mcu_voltage_mv;
        sigfox_ul_payload_monitoring.mcu_temperature_degrees = mcu_temperature_degrees_signed_magnitude;
        // Send monitoring data.
        td1208_status = TD1208_send_frame(sigfox_ul_payload_monitoring.frame, SIGFOX_UL_PAYLOAD_SIZE_MONITORING);
        TD1208_exit_error(SIGFOX_ERROR_BASE_TD1208);
        // Reload watchdog.
        IWDG_reload();
        // Check stack.
        if (ERROR_stack_is_empty() == 0) {
            // Read error stack.
            for (idx = 0; idx < (SIGFOX_UL_PAYLOAD_SIZE_ERROR_STACK >> 1); idx++) {
                error_code = ERROR_stack_read();
                error_stack_frame[(idx << 1) + 0] = (uint8_t) ((error_code >> 8) & 0x00FF);
                error_stack_frame[(idx << 1) + 1] = (uint8_t) ((error_code >> 0) & 0x00FF);
            }
            // Send error stack data.
            td1208_status = TD1208_send_frame(error_stack_frame, SIGFOX_UL_PAYLOAD_SIZE_ERROR_STACK);
            TD1208_exit_error(SIGFOX_ERROR_BASE_TD1208);
            // Reload watchdog.
            IWDG_reload();
            // Reset error stack.
            ERROR_stack_init();
        }
    }
errors:
    return status;
}

/*******************************************************************/
SIGFOX_status_t SIGFOX_get_ep_id(uint8_t* sigfox_ep_id) {
    // Local variables.
    SIGFOX_status_t status = SIGFOX_SUCCESS;
    uint8_t idx = 0;
    // Check parameter.
    if (sigfox_ep_id == NULL) {
        status = SIGFOX_ERROR_NULL_PARAMETER;
        goto errors;
    }
    // Check read flag.
    if (sigfox_ctx.flags.ep_id_read == 0) {
        status = SIGFOX_ERROR_EP_ID_NOT_READ;
        goto errors;
    }
    for (idx = 0; idx < TD1208_SIGFOX_EP_ID_SIZE_BYTES; idx++) {
        sigfox_ep_id[idx] = sigfox_ctx.ep_id[idx];
    }
errors:
    return status;
}

#endif /* PSFE_SIGFOX_MONITORING */
