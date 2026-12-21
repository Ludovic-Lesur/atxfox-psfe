/*
 * print_hw.c
 *
 *  Created on: 29 sep. 2024
 *      Author: Ludo
 */

#include "terminal_hw.h"

#ifndef EMBEDDED_UTILS_DISABLE_FLAGS_FILE
#include "embedded_utils_flags.h"
#endif
#include "error.h"
#include "error_base.h"
#include "mcu_mapping.h"
#include "iwdg.h"
#include "lptim.h"
#include "lpuart.h"
#include "nvic_priority.h"
#include "psfe_flags.h"
#include "terminal.h"
#include "terminal_instance.h"
#include "types.h"
#include "usart.h"

#if (!(defined EMBEDDED_UTILS_TERMINAL_DRIVER_DISABLE) && (EMBEDDED_UTILS_TERMINAL_INSTANCES_NUMBER > 0))

/*** TERMINAL HW functions ***/

/*******************************************************************/
TERMINAL_status_t TERMINAL_HW_init(uint8_t instance, uint32_t baud_rate, TERMINAL_rx_irq_cb_t rx_irq_callback) {
    // Local variables.
    TERMINAL_status_t status = TERMINAL_SUCCESS;
#if ((defined PSFE_SERIAL_MONITORING) && !(defined PSFE_MODE_DEBUG))
    LPUART_status_t lpuart_status = LPUART_SUCCESS;
    LPUART_configuration_t lpuart_config;
#endif
#ifdef PSFE_SIGFOX_MONITORING
    USART_status_t usart_status = USART_SUCCESS;
    USART_configuration_t usart_config;
#endif
    // Check instance.
    switch (instance) {
#if ((defined PSFE_SERIAL_MONITORING) && !(defined PSFE_MODE_DEBUG))
    case TERMINAL_INSTANCE_SERIAL:
        // Init monitoring interface.
        lpuart_config.baud_rate = baud_rate;
        lpuart_config.nvic_priority = NVIC_PRIORITY_SERIAL;
        lpuart_config.rxne_irq_callback = rx_irq_callback;
        lpuart_status = LPUART_init(&LPUART_GPIO_SERIAL, &lpuart_config);
        LPUART_exit_error(TERMINAL_ERROR_BASE_HW_INTERFACE);
        break;
#endif
#ifdef PSFE_SIGFOX_MONITORING
    case TERMINAL_INSTANCE_TD1208:
        // Init TD1208 interface.
        usart_config.clock = RCC_CLOCK_HSI;
        usart_config.baud_rate = baud_rate;
        usart_config.nvic_priority = NVIC_PRIORITY_TD1208_UART;
        usart_config.rxne_irq_callback = rx_irq_callback;
        usart_status = USART_init(USART_INSTANCE_TD1208, &USART_GPIO_TD1208, &usart_config);
        USART_exit_error(TERMINAL_ERROR_BASE_HW_INTERFACE);
        break;
#endif
    default:
        status = TERMINAL_ERROR_INSTANCE;
        goto errors;
    }
    UNUSED(baud_rate);
    UNUSED(rx_irq_callback);
errors:
    return status;
}

/*******************************************************************/
TERMINAL_status_t TERMINAL_HW_de_init(uint8_t instance) {
    // Local variables.
    TERMINAL_status_t status = TERMINAL_SUCCESS;
#if ((defined PSFE_SERIAL_MONITORING) && !(defined PSFE_MODE_DEBUG))
    LPUART_status_t lpuart_status = LPUART_SUCCESS;
#endif
#ifdef PSFE_SIGFOX_MONITORING
    USART_status_t usart_status = USART_SUCCESS;
#endif
    // Check instance.
    switch (instance) {
#if ((defined PSFE_SERIAL_MONITORING) && !(defined PSFE_MODE_DEBUG))
    case TERMINAL_INSTANCE_SERIAL:
        // Release monitoring interface.
        lpuart_status = LPUART_de_init(&LPUART_GPIO_SERIAL);
        LPUART_stack_error(ERROR_BASE_TERMINAL_SERIAL + TERMINAL_ERROR_BASE_HW_INTERFACE);
        break;
#endif
#ifdef PSFE_SIGFOX_MONITORING
    case TERMINAL_INSTANCE_TD1208:
        // Release TD1208 interface.
        usart_status = USART_de_init(USART_INSTANCE_TD1208, &USART_GPIO_TD1208);
        USART_stack_error(ERROR_BASE_TERMINAL_TD1208 + TERMINAL_ERROR_BASE_HW_INTERFACE);
        break;
#endif
    default:
        status = TERMINAL_ERROR_INSTANCE;
        goto errors;
    }
errors:
    return status;
}

/*******************************************************************/
TERMINAL_status_t TERMINAL_HW_enable_rx(uint8_t instance) {
    // Local variables.
    TERMINAL_status_t status = TERMINAL_SUCCESS;
#if ((defined PSFE_SERIAL_MONITORING) && !(defined PSFE_MODE_DEBUG))
    LPUART_status_t lpuart_status = LPUART_SUCCESS;
#endif
#ifdef PSFE_SIGFOX_MONITORING
    USART_status_t usart_status = USART_SUCCESS;
#endif
    // Check instance.
    switch (instance) {
#if ((defined PSFE_SERIAL_MONITORING) && !(defined PSFE_MODE_DEBUG))
    case TERMINAL_INSTANCE_SERIAL:
        // Release monitoring interface.
        lpuart_status = LPUART_enable_rx();
        LPUART_exit_error(TERMINAL_ERROR_BASE_HW_INTERFACE);
        break;
#endif
#ifdef PSFE_SIGFOX_MONITORING
    case TERMINAL_INSTANCE_TD1208:
        // Release TD1208 interface.
        usart_status = USART_enable_rx(USART_INSTANCE_TD1208);
        USART_exit_error(TERMINAL_ERROR_BASE_HW_INTERFACE);
        break;
#endif
    default:
        status = TERMINAL_ERROR_INSTANCE;
        goto errors;
    }
errors:
    return status;
}

/*******************************************************************/
TERMINAL_status_t TERMINAL_HW_disable_rx(uint8_t instance) {
    // Local variables.
    TERMINAL_status_t status = TERMINAL_SUCCESS;
#if ((defined PSFE_SERIAL_MONITORING) && !(defined PSFE_MODE_DEBUG))
    LPUART_status_t lpuart_status = LPUART_SUCCESS;
#endif
#ifdef PSFE_SIGFOX_MONITORING
    USART_status_t usart_status = USART_SUCCESS;
#endif
    // Check instance.
    switch (instance) {
#if ((defined PSFE_SERIAL_MONITORING) && !(defined PSFE_MODE_DEBUG))
    case TERMINAL_INSTANCE_SERIAL:
        // Release monitoring interface.
        lpuart_status = LPUART_disable_rx();
        LPUART_exit_error(TERMINAL_ERROR_BASE_HW_INTERFACE);
        break;
#endif
#ifdef PSFE_SIGFOX_MONITORING
    case TERMINAL_INSTANCE_TD1208:
        // Release TD1208 interface.
        usart_status = USART_disable_rx(USART_INSTANCE_TD1208);
        USART_exit_error(TERMINAL_ERROR_BASE_HW_INTERFACE);
        break;
#endif
    default:
        status = TERMINAL_ERROR_INSTANCE;
        goto errors;
    }
errors:
    return status;
}

/*******************************************************************/
TERMINAL_status_t TERMINAL_HW_write(uint8_t instance, uint8_t* data, uint32_t data_size_bytes) {
    // Local variables.
    TERMINAL_status_t status = TERMINAL_SUCCESS;
#if ((defined PSFE_SERIAL_MONITORING) && !(defined PSFE_MODE_DEBUG))
    LPUART_status_t lpuart_status = LPUART_SUCCESS;
#endif
#ifdef PSFE_SIGFOX_MONITORING
    USART_status_t usart_status = USART_SUCCESS;
#endif
    // Check instance.
    switch (instance) {
#if ((defined PSFE_SERIAL_MONITORING) && !(defined PSFE_MODE_DEBUG))
    case TERMINAL_INSTANCE_SERIAL:
        // Release monitoring interface.
        lpuart_status = LPUART_write(data, data_size_bytes);
        LPUART_exit_error(TERMINAL_ERROR_BASE_HW_INTERFACE);
        break;
#endif
#ifdef PSFE_SIGFOX_MONITORING
    case TERMINAL_INSTANCE_TD1208:
        // Release TD1208 interface.
        usart_status = USART_write(USART_INSTANCE_TD1208, data, data_size_bytes);
        USART_exit_error(TERMINAL_ERROR_BASE_HW_INTERFACE);
        break;
#endif
    default:
        status = TERMINAL_ERROR_INSTANCE;
        goto errors;
    }
    UNUSED(data);
    UNUSED(data_size_bytes);
errors:
    return status;
}

#ifdef EMBEDDED_UTILS_TERMINAL_MODE_BUS
/*******************************************************************/
TERMINAL_status_t TERMINAL_HW_set_destination_address(uint8_t instance, uint8_t destination_address) {
    // Local variables.
    TERMINAL_status_t status = TERMINAL_SUCCESS;
    /* To be implemented */
    UNUSED(instance);
    UNUSED(destination_address);
    return status;
}
#endif

#if (!(defined EMBEDDED_UTILS_AT_MASTER_DRIVER_DISABLE) && (EMBEDDED_UTILS_AT_MASTER_INSTANCES_NUMBER > 0))
/*******************************************************************/
TERMINAL_status_t TERMINAL_HW_delay_milliseconds(uint8_t instance, uint32_t delay_ms) {
    // Local variables.
    TERMINAL_status_t status = TERMINAL_SUCCESS;
    LPTIM_status_t lptim_status = LPTIM_SUCCESS;
    // Unused parameter.
    UNUSED(instance);
    // Reload watchdog.
    IWDG_reload();
    // Perform delay.
    lptim_status = LPTIM_delay_milliseconds(delay_ms, LPTIM_DELAY_MODE_ACTIVE);
    LPTIM_exit_error(TERMINAL_ERROR_BASE_DELAY);
errors:
    return status;
}
#endif

#endif /* EMBEDDED_UTILS_TERMINAL_DRIVER_DISABLE */
