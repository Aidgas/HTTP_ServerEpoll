/* 
 * File:   websocket_parser_common.h
 * Author: sk
 *
 * Created on October 16, 2025, 10:59 AM
 */

#ifndef WEBSOCKET_PARSER_COMMON_H
#define WEBSOCKET_PARSER_COMMON_H

#include "../utils/utils_string.h"
#include "../utils/buffer.h"


#ifdef __cplusplus
extern "C" {
#endif
    
#define WEBSOCKET_FRAME_TYPE__CONTINUE_FRAME                 0x0
#define WEBSOCKET_FRAME_TYPE__TEXT_FRAME                     0x1
#define WEBSOCKET_FRAME_TYPE__BINARY_FRAME                   0x2
#define WEBSOCKET_FRAME_TYPE__CLOSE_FRAME                    0x8
#define WEBSOCKET_FRAME_TYPE__PING_FRAME                     0x9
#define WEBSOCKET_FRAME_TYPE__PONG_FRAME                     0xA
    
#define WEBSOCKET_FRAME_STATUS__NEED_LOAD_FRAME              1
#define WEBSOCKET_FRAME_STATUS__PROCESSING_FRAME             2
    
#define WEBSOCKET_FRAME__FINAL_FRAME 0x1
#define WEBSOCKET_FRAME__NEXT_FRAME 0x2

    
typedef struct {
    bool isFinalFrame, frameNotFullLoaded;
    uint8_t type;
    uint64_t payloadLength, endPos;
    Buffer *payload;
} WebSocket_Parse;

typedef struct {
    char *key;
    Buffer *data;
} WebSocket;


WebSocket_Parse *webSocket_Parse_Create();
void webSocket_Parse_Destroy(WebSocket_Parse *wp);

WebSocket *webSocket_Create(const char *key);
void webSocket_Destroy(WebSocket *w);

#ifdef __cplusplus
}
#endif

#endif /* WEBSOCKET_PARSER_COMMON_H */

