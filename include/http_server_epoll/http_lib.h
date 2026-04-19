/* 
 * File:   HttpParser.h
 * Author: sk
 *
 * Created on February 1, 2024, 8:09 AM
 */

#ifndef HTTPPARSER_H
#define HTTPPARSER_H

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <regex.h>
#include <string.h>
#include <strings.h>
#include <string.h>

#include "../global.h"
#include "http_lib_common.h"
#include "../utils/map/map_str_str.h"
#include "../utils/map/map_str_ref.h"
#include "../utils/utils_string.h"
#include "../utils/str_buf.h"

#ifdef __cplusplus
extern "C" {
#endif


HttpParser  *httpParser_Create(char *buffer, uint32_t lenBuffer);
void         httpParser_DebugPrint(HttpParser* httpParser);
PArray      *httpParser_GetHeader(HttpParser* httpParser, const char *name);
bool         httpParser_ExistHeader(HttpParser* httpParser, const char *name);
bool         httpParser_HeaderIsText(HttpParser* httpParser, const char *name);
bool         httpParser_HeaderIsKeyValue(HttpParser* httpParser, const char *name);
void         httpParser_Destroy(HttpParser* httpParser);
bool         httpParser_Build_Multipart_FormData(HttpParser* httpParser);

HttpParser_HeaderValueList_Item *httpParser_GetHeader_ByFirstText(HttpParser* httpParser, const char *name);

BuilHttp *bildHttp_Create();
void      bildHttp_Destroy(BuilHttp *br);
void      bildHttp_AddFirstHeader(BuilHttp *br, uint16_t code_response, const char *word_response);
void      bildHttp_AddHeader(BuilHttp *br, const char *key, const char *value);
void      bildHttp_AddHeaderIntValue(BuilHttp *br, const char *key, int value);
void      bildHttp_AddEndHeaders(BuilHttp *br);
void      bildHttp_AddBody(BuilHttp *br, const char *body);

#ifdef __cplusplus
}
#endif

#endif /* HTTPPARSER_H */

