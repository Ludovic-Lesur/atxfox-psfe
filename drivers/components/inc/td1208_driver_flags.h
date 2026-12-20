/*
 * td1208_driver_flags.h
 *
 *  Created on: 14 oct. 2024
 *      Author: Ludo
 */

#ifndef __TD1208_DRIVER_FLAGS_H__
#define __TD1208_DRIVER_FLAGS_H__

#include "psfe_flags.h"
#include "terminal_instance.h"

/*** TD1208 driver compilation flags ***/

#ifndef PSFE_SIGFOX_MONITORING
#define TD1208_DRIVER_DISABLE
#endif

#define TD1208_DRIVER_TERMINAL_INSTANCE     TERMINAL_INSTANCE_TD1208
#if (EMBEDDED_UTILS_AT_MASTER_INSTANCES_NUMBER > 1)
#define TD1208_DRIVER_AT_MASTER_INSTANCE    0
#endif

#endif /* __TD1208_DRIVER_FLAGS_H__ */
