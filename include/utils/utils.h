/* 
 * File:   Utils.h
 * Author: sk
 *
 * Created on January 26, 2024, 1:05 PM
 */

#ifndef UTILS_H
#define UTILS_H

//#define _XOPEN_SOURCE         500
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <unistd.h>
#include <sys/time.h>
#include <time.h>
#include <errno.h>

#include "../global.h"

#ifdef __cplusplus
extern "C" {
#endif

static const double EPSILON = 0.00001;

/// @brief      See if two floating point numbers are approximately equal. `a` == `b`
/// @param[in]  a        number 1
/// @param[in]  b        number 2
/// @param[in]  epsilon  A small value such that if the difference between the two numbers is
///                      smaller than this they can safely be considered to be equal.
/// @return     true if the two numbers are approximately equal, and false otherwise
bool u_IsDoubleEq(double a, double b);

/// @brief      See if floating point number `a` is > `b`
/// @param[in]  a        number 1
/// @param[in]  b        number 2
/// @param[in]  epsilon  a small value such that if `a` is > `b` by this amount, `a` is considered
///             to be definitively > `b`
/// @return     true if `a` is definitively > `b`, and false otherwise
bool u_IsDoubleGt(double a, double b);

/// @brief      See if floating point number `a` is < `b`
/// @param[in]  a        number 1
/// @param[in]  b        number 2
/// @param[in]  epsilon  a small value such that if `a` is < `b` by this amount, `a` is considered
///             to be definitively < `b`
/// @return     true if `a` is definitively < `b`, and false otherwise
bool u_IsDoubleLt(double a, double b);

/// @brief      Returns true if `a` is definitively >= `b`, and false otherwise
bool u_IsDoubleGe(double a, double b);

/// @brief      Returns true if `a` is definitively <= `b`, and false otherwise
bool u_IsDoubleLe(double a, double b);

bool u_IsHexChar(char ch);

uint16_t u_Crc16(uint8_t const *data, size_t size);
int64_t u_IPow(int64_t base, uint8_t exp);

void u_SleepMs(unsigned long microseconds);


bool u_IsUint8IsInInterval(int64_t value);

/* Need free */
char *u_GetUuid();

/* Основан на нано секуднах. Need free. */
char *u_GetUuid_TNS_4x8();

/* Need free */
char *u_Uint64_ToBits(uint64_t v);


#ifdef __cplusplus
}
#endif

#endif /* UTILS_H */

