/*
 * terminal_instance.h
 *
 *  Created on: 10 nov. 2024
 *      Author: Ludo
 */

#ifndef __TERMINAL_INSTANCE_H__
#define __TERMINAL_INSTANCE_H__

/*!******************************************************************
 * \enum TERMINAL_instance_t
 * \brief Terminal instances list.
 *******************************************************************/
typedef enum {
    TERMINAL_INSTANCE_SERIAL = 0,
    TERMINAL_INSTANCE_TD1208,
    TERMINAL_INSTANCE_LAST
} TERMINAL_instance_t;

#endif /* __TERMINAL_INSTANCE_H__ */
