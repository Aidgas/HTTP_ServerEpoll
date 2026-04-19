/* 
 * File:   base64_2.h
 * Author: sk
 *
 * Created on October 19, 2025, 2:23 PM
 */

#ifndef BASE64_2_H
#define BASE64_2_H

#include <stdint.h>
#include "../utils/str_buf.h"

#ifdef __cplusplus
extern "C" {
#endif

StrBuf *base64_encode(const uint8_t *bytes_to_encode, unsigned int in_len);
StrBuf *base64_decode(const char *encoded_string);


#ifdef __cplusplus
}
#endif

#endif /* BASE64_2_H */

