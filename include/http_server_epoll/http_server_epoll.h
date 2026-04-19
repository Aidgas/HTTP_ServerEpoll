/* 
 * File:   http_server_epoll.h
 * Author: sk
 *
 * Created on October 8, 2025, 9:56 AM
 */

#ifndef HTTP_SERVER_EPOLL_H
#define HTTP_SERVER_EPOLL_H

//#define _XOPEN_SOURCE 600

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

//#define _XOPEN_SOURCE >= 500

#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <netinet/in.h>
#include <netinet/tcp.h>      /* for TCP_xxx defines */
#include <sys/socket.h>       /* for select */
#include <arpa/inet.h>        /* inet(3) functions */
#include <fcntl.h>
#include <unistd.h>
//#include <sys/time.h>
#include <math.h>
#include <signal.h>
#include <stdbool.h>
#include <regex.h>
#include <sys/stat.h>
#include <sys/epoll.h>

#include "../global.h"
#include "../utils/ptr_array.h"
#include "../utils/map/map_str_ref.h"
#include "../utils/map/map_str_str.h"
#include "../utils/map/map_i32_ref.h"
#include "../utils/pthread_lock.h"
#include "../utils/utils_files.h"

#include "http_server_epoll_common.h"
#include "websocket_parser_common.h"
#include "http_lib.h"

#ifdef __cplusplus
extern "C" {
#endif


HttpServerEpoll *httpServerEpoll_Create(  uint16_t port
                                        , uint8_t mode
                                        , const char *listener
                                        , const char *certificate_pathToCertFile
                                        , const char *certificate_pathToKeyFile
                                        , uint16_t read_buffer_size);

void  httpServerEpoll_Destroy(HttpServerEpoll *hs);
bool  httpServerEpoll_Run(HttpServerEpoll *hs);

bool  httpServerEpoll_HaveError(HttpServerEpoll *hs);
char *httpServerEpoll_GetErrorStr(HttpServerEpoll *hs);

void httpServerEpoll_SetSettingByHost(HttpServerEpoll *hs, const char *hostName, const char *key, const char *value);
char *httpServerEpoll_GetSettingByHost(HttpServerEpoll *hs, const char *hostName, const char *key);

void  httpServerEpoll_AddCallback(HttpServerEpoll *hs, const char *hostName, HttpServerEpoll_Callback* value);
void  httpServerEpoll_AddCallback404(HttpServerEpoll *hs, const char *hostName, HttpServerEpoll_Callback404* value);

const uint8_t httpServerEpoll_getStrMethod(char *method);

#ifdef __cplusplus
}
#endif

#endif /* HTTP_SERVER_EPOLL_H */

