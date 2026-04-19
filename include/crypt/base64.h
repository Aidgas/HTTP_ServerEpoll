/* 
 * File:   base64.h
 * Author: sk
 *
 * Created on 14 ноября 2024 г., 11:11
 */

#ifndef BASE64_H
#define BASE64_H

#include <stdlib.h>
#include <stdbool.h>

#include "../global.h"

#ifdef __cplusplus
extern "C" {
#endif

char *base64_Encode(const unsigned char *data, size_t input_length, size_t *output_length);
unsigned char *base64_Decode(const char *data, size_t input_length, size_t *output_length);

#ifdef __cplusplus
}
#endif

#endif /* BASE64_H */

