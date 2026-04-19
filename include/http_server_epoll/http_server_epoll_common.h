/* 
 * File:   http_server_epoll_common.h
 * Author: sk
 *
 * Created on October 8, 2025, 10:30 AM
 */

#ifndef HTTP_SERVER_EPOLL_COMMON_H
#define HTTP_SERVER_EPOLL_COMMON_H

//#define _XOPEN_SOURCE 600

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

//#define _POSIX_C_SOURCE 201112L

#include <stdbool.h>
#include <time.h>
#include <pthread.h>
#include <openssl/ssl.h>
/*#include <openssl/bio.h>
#include <openssl/err.h>*/


#include "../global.h"
#include "http_lib_common.h"
#include "../utils/ptr_array.h"
#include "../utils/map/map_str_str.h"
#include "../utils/map/map_str_ref.h"
#include "../utils/map/map_i32_ref.h"
#include "../utils/buffer.h"

#ifdef __cplusplus
extern "C" {
#endif
    
#define HTTP_SERVER_EPOLL_VERSION        "1.0.0"
    
#define HTTP_SERVER_EPOLL_MODE__HTTP                0
#define HTTP_SERVER_EPOLL_MODE__HTTPS               1
    
#define HTTP_SERVER_EPOLL_MAXEVENTS                 300
#define HTTP_SERVER_EPOLL_DEFAULT_BUFFER_SIZE       8192
#define HTTP_SERVER_EPOLL_SEND_BUFFER_SIZE          1024
#define HTTP_SERVER_EPOLL_COUNT_EPOLL_WORKERS       3
    
#define HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__TEXT                1
#define HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__FILE                2
#define HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__WEBSOCKET_DATA      3
#define HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__END                 4

#define HTTP_SERVER_EPOLL_REQUEST_METHODS__UNKNOWN                        0
#define HTTP_SERVER_EPOLL_REQUEST_METHODS__GET                            1
#define HTTP_SERVER_EPOLL_REQUEST_METHODS__OPTIONS                        2
#define HTTP_SERVER_EPOLL_REQUEST_METHODS__HEAD                           3
#define HTTP_SERVER_EPOLL_REQUEST_METHODS__POST                           4
#define HTTP_SERVER_EPOLL_REQUEST_METHODS__PUT                            5
#define HTTP_SERVER_EPOLL_REQUEST_METHODS__DELETE                         6
#define HTTP_SERVER_EPOLL_REQUEST_METHODS__TRACE                          7
#define HTTP_SERVER_EPOLL_REQUEST_METHODS__PATCH                          8
#define HTTP_SERVER_EPOLL_REQUEST_METHODS__LINK                           9
#define HTTP_SERVER_EPOLL_REQUEST_METHODS__UNLINK                         10
  
#define HTTP_SERVER_EPOLL_CALLBACK_ITEM_TYPE__STRING                      1
#define HTTP_SERVER_EPOLL_CALLBACK_ITEM_TYPE__REGEX                       2
    
#define HTTP_SERVER_EPOLL_CONNECTION_STAT_ITEM___INTERVAL_ADD_COUNTER_IN_SEC      7
#define HTTP_SERVER_EPOLL_CONNECTION_STAT_ITEM___INTERVAL_DEC_COUNTER_IN_SEC      10
#define HTTP_SERVER_EPOLL_CONNECTION_STAT_ITEM___LIMIT_OFF_CONNECTION_COUNTER     15
      
#define HTTP_SERVER_EPOLL_ERROR__NO_ERROR                                        0
#define HTTP_SERVER_EPOLL_ERROR__THE_CERTIFICATE_FILE_COULD_NOT_BE_UPLOADED      1
#define HTTP_SERVER_EPOLL_ERROR__THE_KEY_FILE_COULD_NOT_BE_UPLOADED              2
#define HTTP_SERVER_EPOLL_ERROR__ERROR_BIND                                      3
#define HTTP_SERVER_EPOLL_ERROR__ERROR_LISTEN                                    4
    
    
typedef struct {
    uint8_t type;
    int socket_id;
    Buffer *frame;
    Buffer *payload;
} HttpServerEpoll_WaitLoadData_WebSocket;
    
typedef struct {
    uint32_t timeAdd, timeLastAdd;
    int socket_id, contentLength;
    HttpParser *currentParser;
} HttpServerEpoll_WaitLoadData;
    
typedef struct {
    uint64_t offset, fileSize;
    char *extFile, *fullPathToFile, *content_type;
    int file, res_code;
    unsigned long file_time_last_modified;
    bool range_parse, range_file;
    int64_t pos_first, pos_last;
    uint8_t *bufferSend;
} HttpServerEpoll_Connection_SendQuenue_SendFile;
    
/*
 * Для type = TYPE__TEXT, value = *StrBuf
 * Для type = TYPE__FILE, value = *HttpServerEpoll_Connection_SendQuenue_SendFile
 */
typedef struct {
    uint8_t type;
    void *value;
} HttpServerEpoll_Connection_SendQuenue;   
    
typedef struct {
    int socket_id, epoll_fd;
    SSL *ssl;
    uint64_t timestamp_index;
    bool init_session;
    time_t time_add;
    PArray *sendQuenue;
    pthread_rwlock_t lock;
    
    bool isWebSocket;
    HttpServerEpoll_WaitLoadData_WebSocket *waitLoadForWebsocket;
    HttpServerEpoll_WaitLoadData *waitLoadData;
} HttpServerEpoll_Connection;
    
typedef struct {
    char *hostName;
    PArray *list_http_server_callback;          //  *HttpServerEpoll_Callback
    void *callback_404;                         //  *HttpServerEpoll_Callback404
    MapSS *settings_key_value;
} HttpServerEpoll_HostSettings;

typedef struct {
    char  *path_to_cert_file
        , *path_to_key_file
        , *listener;           // *, list IP
    uint16_t port;
    //BIO *bio_err;
    //SSL_CTX *ctx;
    bool work;
    uint16_t read_buffer_size;
    uint8_t e_error;
    uint8_t mode;                                // http or https
    MapSS *ext_content_type;                     // [ext] -> [ string content type ]
    MapSR *setting_by_host;                      // ['host'] -> *HttpServerEpoll_HostSettings
    
    MapSR  *CSI_TT;
    MapI32R  *STAT_TT;
    MapI32R  *CONNECTION_TT;
    MapI32R  *WAIT_LOAD_DATA;                    // int32 -> *Buffer
    
    pthread_rwlock_t rwlock__csi_tt;
    pthread_rwlock_t rwlock__stat_tt;
    pthread_rwlock_t rwlock__connection_tt;      // CONNECTION_TT
    //pthread_rwlock_t rwlock__wait_load_data;
} HttpServerEpoll;

typedef struct {
    pthread_t th;
    int epoll_fd;
} HttpServerEpoll_IOWorkerEpoll;

typedef struct {
    int fd;
    Buffer *buffer;
    bool isNoMoreDataToRead;
} HttpServerEpoll_EventData;

typedef struct {
    PArray *queue;                           // EventData*
    pthread_rwlock_t rwlock__queue;
    HttpServerEpoll *hs;
} HttpServerEpoll_ParameterDataProcessingWorkerThread;

typedef struct {
    bool init_ok, stop_socket;
    long len_message;
    char *cmd;
    StrArray *params;
    int len_buffer, socket;
    unsigned char* buffer;
} HttpServerEpoll_ReadCommand;

typedef struct {
    unsigned int time;
    int count;
} HttpServerEpoll_StatSocket;

typedef struct {
    int epoll_fd, numThread;
    HttpServerEpoll *hs;
} HttpServerEpoll_ThreadEpollWorker;

typedef struct {
    unsigned int time_add, time_dec;
    int count_connect;
} HttpServerEpoll_ConnectionStatItem;

typedef struct {
    uint8_t method;
    uint8_t type;
    char *pattern;//, *host;
    regex_t regex;
    bool isRegexCompiled;
    void (*fun)(HttpServerEpoll *hs, int socket, HttpParser *httpParser, PArray *groups_regex_matched);
} HttpServerEpoll_Callback;

typedef struct {
    void (*fun)(HttpServerEpoll *hs, int socket, HttpParser *httpParser);
} HttpServerEpoll_Callback404;


//------------------------------------------------------------------------------
HttpServerEpoll_WaitLoadData_WebSocket *httpServerEpoll_WaitLoadData_WebSocket_Create(int socket_id);
void httpServerEpoll_WaitLoadData_WebSocket_Destroy(HttpServerEpoll_WaitLoadData_WebSocket *v);

HttpServerEpoll_WaitLoadData *httpServerEpoll_WaitLoadData_Create(int socket_id, int contentLength, HttpParser *currentParser);
void httpServerEpoll_WaitLoadData_Destroy(HttpServerEpoll_WaitLoadData *v);

HttpServerEpoll_Callback *httpServerEpoll_Callback_Create(    /*char *host
                                                            , */uint8_t method
                                                            , uint8_t type
                                                            , char *pattern
                                                            , void (*fun)(    HttpServerEpoll *hs
                                                                            , int socket
                                                                            , HttpParser *httpParser
                                                                            , PArray *groups_regex_matched)
);
void httpServerEpoll_Callback_Destroy(HttpServerEpoll_Callback *c);

HttpServerEpoll_Callback404 *httpServerEpoll_Callback404_Create(  void (*fun)(
                                                                                 HttpServerEpoll *hs
                                                                               , int socket
                                                                               , HttpParser *httpParser)
);
void httpServerEpoll_Callback404_Destroy(HttpServerEpoll_Callback404* hs_callback404);


HttpServerEpoll_HostSettings *httpServerEpoll_HostSettings_Create(const char *hostname);
void httpServerEpoll_HostSettings_Destroy(HttpServerEpoll_HostSettings *c);

HttpServerEpoll_Connection_SendQuenue_SendFile *httpServerEpoll_Connection_SendQuenue_SendFile_Create();
void httpServerEpoll_Connection_SendQuenue_SendFile_Destroy(HttpServerEpoll_Connection_SendQuenue_SendFile *c);

HttpServerEpoll_Connection_SendQuenue *httpServerEpoll_Connection_SendQuenue_Create(uint8_t type, void *value);
void httpServerEpoll_Connection_SendQuenue_Destroy(HttpServerEpoll_Connection_SendQuenue *c);

HttpServerEpoll_ConnectionStatItem *httpServerEpoll_connectionStatItem_Create();
void httpServerEpoll_connectionStatItem_Destroy(HttpServerEpoll_ConnectionStatItem *c);

HttpServerEpoll_Connection *httpServerEpoll_Connection_Create();
void httpServerEpoll_Connection_Destroy(HttpServerEpoll_Connection *c);

HttpServerEpoll_ThreadEpollWorker *httpServerEpoll_ThreadEpollWorker_Create(int epoll_fd, HttpServerEpoll *hs, int numThread);
void httpServerEpoll_ThreadEpollWorker_Destroy(HttpServerEpoll_ThreadEpollWorker *c);

HttpServerEpoll_StatSocket *httpServerEpoll_statSocket_Create();
void httpServerEpoll_statSocket_Destroy(HttpServerEpoll_StatSocket *c);

HttpServerEpoll_ReadCommand *httpServerEpoll_readCommand_Create();
void httpServerEpoll_readCommand_DebugPrint(HttpServerEpoll_ReadCommand *c);
void httpServerEpoll_readCommand_Destroy(HttpServerEpoll_ReadCommand *c);

HttpServerEpoll_IOWorkerEpoll *httpServerEpoll_ioWorkerEpoll_Create();
void httpServerEpoll_ioWorkerEpoll_Destroy(HttpServerEpoll_IOWorkerEpoll *c);

HttpServerEpoll_EventData *httpServerEpoll_eventData_Create();
void httpServerEpoll_eventData_Destroy(HttpServerEpoll_EventData *c);

HttpServerEpoll_ParameterDataProcessingWorkerThread *httpServerEpoll_parameterDataProcessingWorkerThread_Create();
void httpServerEpoll_parameterDataProcessingWorkerThread_Destroy(HttpServerEpoll_ParameterDataProcessingWorkerThread *c);


#ifdef __cplusplus
}
#endif

#endif /* HTTP_SERVER_EPOLL_COMMON_H */

