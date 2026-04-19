/* 
 * File:   websocket_parser.h
 * Author: sk
 *
 * Created on October 16, 2025, 10:58 AM
 */

#ifndef WEBSOCKET_PARSER_H
#define WEBSOCKET_PARSER_H

#include "websocket_parser_common.h"
#include "../utils/str_buf.h"

#ifdef __cplusplus
extern "C" {
#endif

StrBuf          *webSocket_CreateAnswerHandshake(const char *key);
WebSocket_Parse *webSocket_ParseFrame(Buffer *buffer);
Buffer          *webSocket_MakeFrame(uint8_t type, uint8_t *data, uint32_t sizeData, int options);
void             webSocket_DebugPrint(WebSocket_Parse *ws);

#ifdef __cplusplus
}
#endif

#endif /* WEBSOCKET_PARSER_H */

