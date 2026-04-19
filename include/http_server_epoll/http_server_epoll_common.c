#include "http_server_epoll_common.h"
#include "http_lib.h"

HttpServerEpoll_WaitLoadData_WebSocket *httpServerEpoll_WaitLoadData_WebSocket_Create(int socket_id)
{
    HttpServerEpoll_WaitLoadData_WebSocket *result  = g_Mallocf( sizeof(HttpServerEpoll_WaitLoadData_WebSocket) );
    result->socket_id       = socket_id;
    result->frame           = buf_Create();
    result->payload         = buf_Create();
    return result;
}

void httpServerEpoll_WaitLoadData_WebSocket_Destroy(HttpServerEpoll_WaitLoadData_WebSocket *v)
{
    if (v == NULL) {
        return;
    }
    
    buf_Destroy(v->frame);
    buf_Destroy(v->payload);
    free(v);
}

HttpServerEpoll_WaitLoadData *httpServerEpoll_WaitLoadData_Create(int socket_id, int contentLength, HttpParser *currentParser)
{
    HttpServerEpoll_WaitLoadData *result  = g_Mallocf( sizeof(HttpServerEpoll_WaitLoadData) );
    result->socket_id       = socket_id;
    result->currentParser   = currentParser;
    result->timeAdd         = time(NULL);
    result->timeLastAdd     = time(NULL);
    result->contentLength   = contentLength;
    return result;
}

void httpServerEpoll_WaitLoadData_Destroy(HttpServerEpoll_WaitLoadData *v)
{
    if (v == NULL) {
        return;
    }
    
    httpParser_Destroy(v->currentParser);
    free(v);
}

HttpServerEpoll_Callback *httpServerEpoll_Callback_Create(    /*char *host
                                                            , */uint8_t method
                                                            , uint8_t type
                                                            , char *pattern
                                                            , void (*fun)(    HttpServerEpoll *hs
                                                                            , int socket
                                                                            , HttpParser *httpParser
                                                                            , PArray *groups_regex_matched)
) {
    HttpServerEpoll_Callback *result  = g_Mallocf( sizeof(HttpServerEpoll_Callback) );
    //result->host                = ustr_StrNew(host);
    result->method              = method;
    result->type                = type;
    result->pattern             = ustr_StrNew(pattern);
    result->fun                 = fun;
    result->isRegexCompiled     = false;
    
    if (type == HTTP_SERVER_EPOLL_CALLBACK_ITEM_TYPE__REGEX) {
        int reti = regcomp(&result->regex, result->pattern, REG_EXTENDED);
        if (reti == 0) {
            result->isRegexCompiled = true;
        }
        else {
            char errorBuf[50];
            regerror(reti, &result->regex, errorBuf, 50);
            printf("Error regcomp: '%s' (%s)\n", errorBuf, errorBuf);
        }
    }
    
    return result;
}

void httpServerEpoll_Callback_Destroy(HttpServerEpoll_Callback *c)
{
    if (c == NULL) {
        return;
    }
    
    //free(c->host);
    free(c->pattern);
    
    if (c->isRegexCompiled) {
        regfree(&c->regex);
    }
    
    free(c);
}

//------------------------------------------------------------------------------
HttpServerEpoll_Callback404 *httpServerEpoll_Callback404_Create(  void (*fun)(    HttpServerEpoll *hs
                                                                                , int socket
                                                                                , HttpParser *httpParser)
) {
    HttpServerEpoll_Callback404* result = g_Mallocf( sizeof(HttpServerEpoll_Callback404) );
    result->fun      = fun;
    return result;
}
//------------------------------------------------------------------------------
void httpServerEpoll_Callback404_Destroy(HttpServerEpoll_Callback404* hs_callback404)
{
    if (hs_callback404 == NULL) {
        return;
    }
    
    free(hs_callback404);
}

HttpServerEpoll_HostSettings *httpServerEpoll_HostSettings_Create(const char *hostname)
{
    HttpServerEpoll_HostSettings *result   = g_Mallocf(sizeof(HttpServerEpoll_HostSettings));
    result->hostName                       = ustr_StrNew(hostname);
    result->list_http_server_callback      = pa_Create((void (*)(void*)) &httpServerEpoll_Callback_Destroy);
    result->callback_404                  = NULL;
    result->settings_key_value             = mapStrStr_Create();
    return result;
}

void httpServerEpoll_HostSettings_Destroy(HttpServerEpoll_HostSettings *c)
{
    if (c == NULL) {
        return;
    }
    
    pa_Destroy(c->list_http_server_callback, false);
    httpServerEpoll_Callback404_Destroy(c->callback_404);
    
    mapStrStr_Destroy(c->settings_key_value);
    free(c->hostName);
    free(c);
}

HttpServerEpoll_Connection_SendQuenue_SendFile *httpServerEpoll_Connection_SendQuenue_SendFile_Create()
{
    HttpServerEpoll_Connection_SendQuenue_SendFile *result = g_Mallocf(sizeof(HttpServerEpoll_Connection_SendQuenue_SendFile));
    result->extFile = NULL;
    result->fullPathToFile = NULL;
    result->content_type = NULL;
    result->file = 0;
    result->offset = 0;
    result->fileSize = 0;
    result->range_parse = false;
    result->range_file = false;
    result->pos_first = -1;
    result->pos_last = -1;
    result->res_code = 0;
    result->file_time_last_modified = 0;
    result->bufferSend = NULL;
    return result;
}

void httpServerEpoll_Connection_SendQuenue_SendFile_Destroy(HttpServerEpoll_Connection_SendQuenue_SendFile *c)
{
    if (c == NULL) {
        return;
    }
    
    if (c->file != 0) {
        close(c->file);
    }
    free(c->bufferSend);
    free(c->extFile);
    free(c->fullPathToFile);
    free(c->content_type);
    free(c);
}

HttpServerEpoll_Connection_SendQuenue *httpServerEpoll_Connection_SendQuenue_Create(uint8_t type, void *value)
{
    HttpServerEpoll_Connection_SendQuenue *result = g_Mallocf(sizeof(HttpServerEpoll_Connection_SendQuenue));
    result->type   = type;
    result->value  = value;
    return result;
}

void httpServerEpoll_Connection_SendQuenue_Destroy(HttpServerEpoll_Connection_SendQuenue *c)
{
    if (c == NULL) {
        return;
    }
    
    if (c->type == HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__TEXT) {
        sbuf_Destroy(c->value);
    }
    else if (c->type == HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__FILE) {
        httpServerEpoll_Connection_SendQuenue_SendFile_Destroy(c->value);
    }
    else if (c->type == HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__WEBSOCKET_DATA) {
        buf_Destroy(c->value);
    }
    
    free(c);
}

HttpServerEpoll_ConnectionStatItem *httpServerEpoll_connectionStatItem_Create()
{
    HttpServerEpoll_ConnectionStatItem *result = g_Mallocf(sizeof(HttpServerEpoll_ConnectionStatItem));
    result->count_connect = 0;
    result->time_add = 0;
    result->time_dec = 0;
    
    return result;
}

void httpServerEpoll_connectionStatItem_Destroy(HttpServerEpoll_ConnectionStatItem *c)
{
    free(c);
}

HttpServerEpoll_Connection *httpServerEpoll_Connection_Create()
{
    HttpServerEpoll_Connection* result = g_Mallocf(sizeof(HttpServerEpoll_Connection));
    result->socket_id = 0;
    result->epoll_fd = 0;
    result->ssl = NULL;
    
    result->timestamp_index = 0;
    result->init_session = false;
    
    result->time_add   = 0;
    result->sendQuenue = pa_Create((void (*)(void*)) &httpServerEpoll_Connection_SendQuenue_Destroy);
    
    result->waitLoadForWebsocket = NULL;
    result->waitLoadData = NULL;
    result->isWebSocket  = false;
    
    pthread_rwlock_init(&result->lock, NULL);
    return result;
}

void httpServerEpoll_Connection_Destroy(HttpServerEpoll_Connection *c)
{
    if (c == NULL) {
        return;
    }
    
    if (c->ssl != NULL) {
        SSL_shutdown(c->ssl);
        SSL_free(c->ssl);
    }
    pa_Destroy(c->sendQuenue, false);
    pthread_rwlock_destroy(&c->lock);
    free(c);
}

HttpServerEpoll_ThreadEpollWorker *httpServerEpoll_ThreadEpollWorker_Create(int epoll_fd, HttpServerEpoll *hs, int numThread)
{
    HttpServerEpoll_ThreadEpollWorker *result = g_Mallocf(sizeof(HttpServerEpoll_ThreadEpollWorker));
    result->epoll_fd    = epoll_fd;
    result->hs          = hs;
    result->numThread   = numThread;
    return result;
}

void httpServerEpoll_ThreadEpollWorker_Destroy(HttpServerEpoll_ThreadEpollWorker *c)
{
    free(c);
}

HttpServerEpoll_StatSocket *httpServerEpoll_statSocket_Create()
{
    HttpServerEpoll_StatSocket *result = g_Mallocf(sizeof(HttpServerEpoll_StatSocket));
    result->count = 0;
    result->time = 0;
    
    return result;
}

void httpServerEpoll_statSocket_Destroy(HttpServerEpoll_StatSocket *c)
{
    free(c);
}

HttpServerEpoll_ReadCommand *httpServerEpoll_readCommand_Create()
{
    HttpServerEpoll_ReadCommand *result = g_Mallocf(sizeof(HttpServerEpoll_ReadCommand));
    result->buffer      = NULL;
    result->cmd         = NULL;
    result->init_ok     = false;
    result->stop_socket = false;
    result->len_buffer  = 0;
    result->socket      = 0;
    result->len_message = 0;
    result->params      = sa_Create();
    
    return result;
}

void httpServerEpoll_readCommand_DebugPrint(HttpServerEpoll_ReadCommand *c)
{
    if (c == NULL) {
        return;
    }
    
    printf("readCommand cmd: '%s', socket: %d, ", c->cmd, c->socket);
    
    if (c->params != NULL) {
        printf("count params: %u\n", c->params->len);
        
        for (uint32_t i = 0; i < c->params->len; i++) {
            printf("[%u]: '%s'\n", i, c->params->list[i]);
        }
    }
}

void httpServerEpoll_readCommand_Destroy(HttpServerEpoll_ReadCommand *c)
{
    if (c == NULL) {
        return;
    }
    
    free(c->buffer);
    free(c->cmd);
    sa_Destroy(c->params);
    free(c);
}

HttpServerEpoll_IOWorkerEpoll *httpServerEpoll_ioWorkerEpoll_Create()
{
    HttpServerEpoll_IOWorkerEpoll *result = g_Mallocf(sizeof(HttpServerEpoll_IOWorkerEpoll));
    result->epoll_fd = 0;
    return result;
}

void httpServerEpoll_ioWorkerEpoll_Destroy(HttpServerEpoll_IOWorkerEpoll *c)
{
    free(c);
}

HttpServerEpoll_EventData *httpServerEpoll_eventData_Create()
{
    HttpServerEpoll_EventData *result = g_Mallocf(sizeof(HttpServerEpoll_EventData));
    result->fd      = -1;
    result->buffer  = buf_Create();
    result->isNoMoreDataToRead   = false;
    
    return result;
}

void httpServerEpoll_eventData_Destroy(HttpServerEpoll_EventData *c)
{
    if (c == NULL) {
        return;
    }
    
    buf_Destroy(c->buffer);
    free(c);
}

HttpServerEpoll_ParameterDataProcessingWorkerThread *httpServerEpoll_parameterDataProcessingWorkerThread_Create(HttpServerEpoll *hs)
{
    HttpServerEpoll_ParameterDataProcessingWorkerThread *result = g_Mallocf(sizeof(HttpServerEpoll_ParameterDataProcessingWorkerThread));
    result->queue = pa_Create((void (*)(void*)) &httpServerEpoll_eventData_Destroy);
    result->hs    = hs;
    pthread_rwlock_init(&result->rwlock__queue, NULL);
    
    return result;
}

void httpServerEpoll_parameterDataProcessingWorkerThread_Destroy(HttpServerEpoll_ParameterDataProcessingWorkerThread *c)
{
    if (c == NULL) {
        return;
    }
    
    pthread_rwlock_destroy(&c->rwlock__queue);
    pa_Destroy(c->queue, false);
    free(c);
}

