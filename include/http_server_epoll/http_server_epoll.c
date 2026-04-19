#include "http_server_epoll.h"
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <pthread.h>
#include <signal.h>

#include "websocket_parser.h"

//------------------------------------------------------------------------------
static SSL_CTX *__initialize_ctx(HttpServerEpoll *hs, const char *pem_file, const char *key_file);
static void *thread_epoll_worker(void *arg);
static void __exec_websocket(HttpServerEpoll *hs, int socket, uint8_t type, Buffer *payload);
static void  __exec_cmd(HttpServerEpoll *hs, int socket, HttpParser *httpParser);
static int   __setnonblocking( int sock );
static void  __create_socket_data(HttpServerEpoll *hs, int epoll_fd, int socket_id, SSL *ssl);
//------------------------------------------------------------------------------
HttpServerEpoll *httpServerEpoll_Create(  uint16_t port
                                        , uint8_t mode
                                        , const char *listener
                                        , const char *certificate_pathToCertFile
                                        , const char *certificate_pathToKeyFile
                                        , uint16_t read_buffer_size
) {
    if (
            mode == HTTP_SERVER_EPOLL_MODE__HTTPS
        &&  (
                   certificate_pathToCertFile == NULL
                || certificate_pathToKeyFile == NULL
                || ! uf_FileExists(certificate_pathToCertFile)
                || ! uf_FileExists(certificate_pathToKeyFile)
            )
    ) {
        return NULL;
    }
    
    HttpServerEpoll *result = g_Mallocf(sizeof(HttpServerEpoll));
    result->port                        = port;
    result->mode                        = mode;
    result->listener                    = ustr_StrNew(listener);
    result->path_to_cert_file           = ustr_StrNew(certificate_pathToCertFile);
    result->path_to_key_file            = ustr_StrNew(certificate_pathToKeyFile);
    result->read_buffer_size            = read_buffer_size;
    result->e_error                     = HTTP_SERVER_EPOLL_ERROR__NO_ERROR;
    result->work                        = true;
    result->ext_content_type            = mapStrStr_Create();
    
    pthread_rwlock_init(&result->rwlock__csi_tt, NULL);
    pthread_rwlock_init(&result->rwlock__stat_tt, NULL);
    pthread_rwlock_init(&result->rwlock__connection_tt, NULL);
    //pthread_rwlock_init(&result->rwlock__wait_load_data, NULL);
    
    result->setting_by_host     = mapStrRef_Create();
    result->CSI_TT              = mapStrRef_Create();
    result->CONNECTION_TT       = mapI32Ref_Create();
    result->STAT_TT             = mapI32Ref_Create();
    //result->WAIT_LOAD_DATA      = mapI32Ref_Create();
    
    mapStrStr_Set(result->ext_content_type, "css", "text/css");
    mapStrStr_Set(result->ext_content_type, "htm", "text/html");
    mapStrStr_Set(result->ext_content_type, "html", "text/html");
    mapStrStr_Set(result->ext_content_type, "pdf", "application/pdf");
    mapStrStr_Set(result->ext_content_type, "json", "application/json");
    mapStrStr_Set(result->ext_content_type, "zip", "application/zip");
    mapStrStr_Set(result->ext_content_type, "txt", "text/plain");
    mapStrStr_Set(result->ext_content_type, "stm", "text/html");
    mapStrStr_Set(result->ext_content_type, "jad", "text/vnd.sun.j2me.app-descriptor");
    mapStrStr_Set(result->ext_content_type, "bas", "text/plain");
    mapStrStr_Set(result->ext_content_type, "c", "text/x-c");
    mapStrStr_Set(result->ext_content_type, "h", "text/plain");
    mapStrStr_Set(result->ext_content_type, "cpp", "text/plain");
    mapStrStr_Set(result->ext_content_type, "s", "text/x-asm");
    mapStrStr_Set(result->ext_content_type, "curl", "text/vnd.curl");
    mapStrStr_Set(result->ext_content_type, "dcurl", "text/vnd.curl.dcurl");
    mapStrStr_Set(result->ext_content_type, "java", "text/x-java-source,java");
    mapStrStr_Set(result->ext_content_type, "ttl", "text/turtle");
    mapStrStr_Set(result->ext_content_type, "jpg", "image/jpeg");
    mapStrStr_Set(result->ext_content_type, "jpe", "image/jpeg");
    mapStrStr_Set(result->ext_content_type, "jpeg", "image/jpeg");
    mapStrStr_Set(result->ext_content_type, "png", "image/png");
    mapStrStr_Set(result->ext_content_type, "tif", "image/tiff");
    mapStrStr_Set(result->ext_content_type, "tiff", "image/tiff");
    mapStrStr_Set(result->ext_content_type, "ico", "image/x-icon");
    mapStrStr_Set(result->ext_content_type, "bmp", "image/bmp");
    mapStrStr_Set(result->ext_content_type, "gif", "image/gif");
    mapStrStr_Set(result->ext_content_type, "ief", "image/ief");
    mapStrStr_Set(result->ext_content_type, "djvu", "image/vnd.djvu");
    mapStrStr_Set(result->ext_content_type, "djv", "image/vnd.djvu");
    mapStrStr_Set(result->ext_content_type, "svg", "image/svg+xml");
    mapStrStr_Set(result->ext_content_type, "wbmp", "image/vnd.wap.wbmp");
    mapStrStr_Set(result->ext_content_type, "wav", "audio/x-wav");
    mapStrStr_Set(result->ext_content_type, "aif", "audio/x-aiff");
    mapStrStr_Set(result->ext_content_type, "aifc", "audio/x-aiff");
    mapStrStr_Set(result->ext_content_type, "aiff", "audio/x-aiff");
    mapStrStr_Set(result->ext_content_type, "m3u", "audio/x-mpegurl");
    mapStrStr_Set(result->ext_content_type, "ra", "audio/x-pn-realaudio");
    mapStrStr_Set(result->ext_content_type, "ram", "audio/x-pn-realaudio");
    mapStrStr_Set(result->ext_content_type, "kar", "audio/midi");
    mapStrStr_Set(result->ext_content_type, "mid", "audio/midi");
    mapStrStr_Set(result->ext_content_type, "midi", "audio/midi");
    mapStrStr_Set(result->ext_content_type, "js", "application/javascript");
    
    mapStrStr_Set(result->ext_content_type, "z", "application/x-compress");
    mapStrStr_Set(result->ext_content_type, "cpio", "application/x-cpio");
    mapStrStr_Set(result->ext_content_type, "gz", "application/x-gzip");
    mapStrStr_Set(result->ext_content_type, "tgz", "application/x-gzip");
    mapStrStr_Set(result->ext_content_type, "bz", "application/x-bzip");
    mapStrStr_Set(result->ext_content_type, "bz2", "application/x-bzip2");
    mapStrStr_Set(result->ext_content_type, "dvi", "application/x-dvi");
    mapStrStr_Set(result->ext_content_type, "gtar", "application/x-gtar");
    mapStrStr_Set(result->ext_content_type, "hdf", "application/x-hdf");
    mapStrStr_Set(result->ext_content_type, "iii", "application/x-iphone");
    mapStrStr_Set(result->ext_content_type, "js", "application/x-javascript");
    mapStrStr_Set(result->ext_content_type, "mdb", "application/x-msaccess");
    mapStrStr_Set(result->ext_content_type, "dll", "application/x-msdownload");
    mapStrStr_Set(result->ext_content_type, "tcl", "application/x-tcl");
    mapStrStr_Set(result->ext_content_type, "tar", "application/x-tar");
    mapStrStr_Set(result->ext_content_type, "sh", "application/x-sh");
    mapStrStr_Set(result->ext_content_type, "rar", "application/x-rar-compressed");
    mapStrStr_Set(result->ext_content_type, "7z", "application/x-7z-compressed");
    mapStrStr_Set(result->ext_content_type, "mmf", "application/x-smaf");
    mapStrStr_Set(result->ext_content_type, "ace", "application/x-ace-compressed");
    
    mapStrStr_Set(result->ext_content_type, "ppd", "application/vnd.cups-ppd");
    mapStrStr_Set(result->ext_content_type, "xpi", "application/x-xpinstall");
    mapStrStr_Set(result->ext_content_type, "exe", "application/exe");
    mapStrStr_Set(result->ext_content_type, "apk", "application/vnd.android.package-archive");
    mapStrStr_Set(result->ext_content_type, "torrent", "application/x-bittorren");
    mapStrStr_Set(result->ext_content_type, "tpl", "application/vnd.groove-tool-template");
    mapStrStr_Set(result->ext_content_type, "jar", "application/java-archive");
    mapStrStr_Set(result->ext_content_type, "docx", "application/vnd.openxmlformats-officedocument.wordprocessingml.document");
    mapStrStr_Set(result->ext_content_type, "doc", "application/x-doc");
    mapStrStr_Set(result->ext_content_type, "otf", "application/x-font-otf");
    mapStrStr_Set(result->ext_content_type, "ttf", "application/x-font-ttf");
    mapStrStr_Set(result->ext_content_type, "mp2", "video/mpeg");
    mapStrStr_Set(result->ext_content_type, "mpa", "video/mpeg");
    mapStrStr_Set(result->ext_content_type, "mpe", "video/mpeg");
    mapStrStr_Set(result->ext_content_type, "mpeg", "video/mpeg");
    mapStrStr_Set(result->ext_content_type, "mpg", "video/mpeg");
    mapStrStr_Set(result->ext_content_type, "mpv2", "video/mpeg");
    mapStrStr_Set(result->ext_content_type, "mp4", "video/mp4");
    mapStrStr_Set(result->ext_content_type, "avi", "video/x-msvideo");
    mapStrStr_Set(result->ext_content_type, "viv", "video/vnd.vivo");
    mapStrStr_Set(result->ext_content_type, "dwf", "model/vnd.dwf");
    
    //result->bio_err = NULL;
    
    /*if (mode == HTTP_SERVER_EPOLL_MODE__HTTPS) {
        // Build our SSL context 
        result->ctx = __initialize_ctx(result, result->path_to_key_file, result->path_to_pem_file);
    }
    else {
        result->ctx = NULL;
    }*/
    
    return result;
}
//------------------------------------------------------------------------------
void  httpServerEpoll_Destroy(HttpServerEpoll *hs)
{
    if (hs == NULL) {
        return;
    }
    
    mapStrRef_Destroy(hs->CSI_TT);
    mapI32Ref_Destroy(hs->CONNECTION_TT);
    mapI32Ref_Destroy(hs->STAT_TT);
    //mapI32Ref_Destroy(hs->WAIT_LOAD_DATA);
    
    pthread_rwlock_destroy(&hs->rwlock__csi_tt);
    pthread_rwlock_destroy(&hs->rwlock__connection_tt);
    pthread_rwlock_destroy(&hs->rwlock__stat_tt);
    //pthread_rwlock_destroy(&hs->rwlock__wait_load_data);
    
    free(hs->listener);
    free(hs->path_to_key_file);
    free(hs->path_to_cert_file);
    
    mapStrStr_Destroy(hs->ext_content_type);
    
    free(hs);
}
//------------------------------------------------------------------------------
void __sigpipe_handle(int signum) {
    printf("Caught signal SIGPIPE %d\n", signum);
}
//------------------------------------------------------------------------------
static SSL_CTX *__initialize_ctx(HttpServerEpoll *hs, const char *pem_file, const char *key_file)
{
    /* Set up a SIGPIPE handler */
    /* Назначаем обработчик сигнала SIGPIPE который нам может послать ОС при попытки записи в закрытое соединение*/
    signal(SIGPIPE, __sigpipe_handle);
    
    /* Create our context*/
    SSL_CTX* ctx= SSL_CTX_new( SSLv23_server_method() );
    //SSL_CTX* ctx= SSL_CTX_new(TLS_server_method());
    SSL_CTX_set_options(ctx, SSL_OP_SINGLE_DH_USE);

    /* Load our keys and certificates*/
    if ( ! (SSL_CTX_use_certificate_file(ctx, pem_file, SSL_FILETYPE_PEM))) {
        hs->e_error = HTTP_SERVER_EPOLL_ERROR__THE_CERTIFICATE_FILE_COULD_NOT_BE_UPLOADED;
        return NULL;
    }

    if ( ! (SSL_CTX_use_PrivateKey_file(ctx, key_file, SSL_FILETYPE_PEM))) {
        hs->e_error = HTTP_SERVER_EPOLL_ERROR__THE_KEY_FILE_COULD_NOT_BE_UPLOADED;
        return NULL;
    }

    return ctx;
}
//------------------------------------------------------------------------------
static void __sigpipe_handler(int signal) { }
//------------------------------------------------------------------------------
bool httpServerEpoll_Run(HttpServerEpoll *hServer)
{
    if (hServer == NULL) {
        return false;
    }
    
    sigset_t blockedSignal; 
    sigemptyset(&blockedSignal);    
    sigaddset(&blockedSignal, SIGPIPE); 
    if (pthread_sigmask(SIG_BLOCK, &blockedSignal, NULL) != 0) {
        return false;
    }
    
    struct sigaction sh;
    struct sigaction osh;

    sh.sa_handler = &__sigpipe_handler; //Can set to SIG_IGN
    // Restart interrupted system calls
    sh.sa_flags = SA_RESTART;

    // Block every signal during the handler
    sigemptyset(&sh.sa_mask);

    if (sigaction(SIGPIPE, &sh, &osh) < 0) {
        return false;
    }
    
    int sd, value = 1;
    struct sockaddr_in addr;
    
    addr.sin_family       = AF_INET;
    addr.sin_port         = htons( hServer->port );
    addr.sin_addr.s_addr  = INADDR_ANY;
    
    // Create server socket
    if( (sd = socket(addr.sin_family, SOCK_STREAM, 0)) < 0 ) {
        perror("socket error");
        return false;
    }
    
    /* We don't want bind() to fail with EBUSY */
    if ( setsockopt(sd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &value, sizeof(value)) < 0 ) {
        close(sd);
        return false;
    }

    if ( setsockopt(sd, SOL_SOCKET, SO_KEEPALIVE, &value, sizeof(value)) < 0 ) {
        close(sd);
        return false;
    }
    
    // Bind socket to address
    if (bind(sd, (struct sockaddr*) &addr, sizeof(addr)) != 0) {
        hServer->e_error = HTTP_SERVER_EPOLL_ERROR__ERROR_BIND;
        close(sd);
        return false;
    }

    // Start listing on the socket
    if (listen(sd, SOMAXCONN) < 0) {
        hServer->e_error = HTTP_SERVER_EPOLL_ERROR__ERROR_LISTEN;
        close(sd);
        return false;
    }
    
    HttpServerEpoll_IOWorkerEpoll workersIO[ HTTP_SERVER_EPOLL_COUNT_EPOLL_WORKERS ];

    for(int f = 0; f < HTTP_SERVER_EPOLL_COUNT_EPOLL_WORKERS; f++)
    {
        workersIO[f].epoll_fd = epoll_create1(0);

        if (workersIO[f].epoll_fd == -1) {
            perror ("epoll_create");
            abort ();
        }

        int flags;
        if ((flags = fcntl(workersIO[f].epoll_fd, F_GETFD, NULL)) < 0) {
            perror("fcntl(%d, F_GETFD)");
            abort ();
        }
        
        if ( ! (flags & FD_CLOEXEC) ) {
            if (fcntl(workersIO[f].epoll_fd, F_SETFD, flags | FD_CLOEXEC) == -1) {
                perror("fcntl(%d, F_SETFD)");
                abort ();
            }
        }

        pthread_attr_t pattr55;
        // set thread create attributes
        pthread_attr_init(&pattr55);
        pthread_attr_setdetachstate(&pattr55, PTHREAD_CREATE_DETACHED);
        
        pthread_create(   &workersIO[f].th
                        , &pattr55
                        , thread_epoll_worker
                        , httpServerEpoll_ThreadEpollWorker_Create(workersIO[f].epoll_fd, hServer, f + 1)
                    );
    }
    
    socklen_t addlen = 0;
    int index_worker = 0;
    struct sockaddr_in remoteaddr; // client address

    socklen_t len = 0;
    struct sockaddr_storage addr2;
    char ipstr[INET6_ADDRSTRLEN] = "";
    
    char *dataTime = dt_DateTimeFromFmt("%d.%m.%Y %H:%M:%S");
    printf("=== HTTP SERVER EPOLL RUN - %s:%d START [v %s] === %s === \n"
            , hServer->listener
            , hServer->port
            , HTTP_SERVER_EPOLL_VERSION
            , dataTime);
    
    free(dataTime);
    
    bool not_limit_listener   = true;
    StrArray* listener_list_ips = sa_Create();
    
    if (strcmp(hServer->listener, "*") != 0) {
        not_limit_listener = false;

        StrArray* list_ips = ustr_StrSplit(hServer->listener, ',', 0);

        for (uint32_t k = 0; k < list_ips->len; k++) {
            ustr_StrTrim(list_ips->list[k]);
            sa_Add(listener_list_ips, list_ips->list[k]);
        }
        
        sa_Destroy(list_ips);
    }
    
    char IPv4[INET_ADDRSTRLEN];
    char IPv6[INET6_ADDRSTRLEN];
    bool found_ip;
    
    SSL_CTX *ctx = NULL;
    bool result = true;
    
    if (hServer->mode == HTTP_SERVER_EPOLL_MODE__HTTPS) {
        /* Initialize OpenSSL */
        SSL_load_error_strings();
        SSL_library_init();
        OpenSSL_add_all_algorithms();
        
        /* Get a server context for our use */
        if (! ( ctx = __initialize_ctx(hServer, hServer->path_to_cert_file, hServer->path_to_key_file)) ) {
            result = false;
            goto exit;
        }
    }

    int socket_client = 0, rc = 0;
    
    while(true)
    {
        addlen = sizeof(remoteaddr);
        socket_client = accept( sd, (struct sockaddr* )&remoteaddr, &addlen);

        if ( socket_client < 0 ) {
            perror("error accept 1");
            close( socket_client );
            close( sd );
            sa_Destroy( listener_list_ips );
            exit( EXIT_FAILURE );
        }
        
        //if( file_exists(path_to_geoip_dat) )
        {
            len = sizeof addr2;
            
            if( getpeername(socket_client, (struct sockaddr*)&addr2, &len) < 0 )
            {
                shutdown( socket_client, SHUT_RDWR );
                close(socket_client);
                continue;
            }

            // deal with both IPv4 and IPv6:
            if (addr2.ss_family == AF_INET)
            {
                struct sockaddr_in *s = (struct sockaddr_in *)&addr2;
                //port = ntohs(s->sin_port);
                inet_ntop(AF_INET, &s->sin_addr, ipstr, sizeof ipstr);
            }
            else // AF_INET6
            {
                struct sockaddr_in6 *s = (struct sockaddr_in6 *)&addr2;
                //port = ntohs(s->sin6_port);
                inet_ntop(AF_INET6, &s->sin6_addr, ipstr, sizeof ipstr);
            }
            
            if( strlen(ipstr) == 0 )
            {
                shutdown( socket_client, SHUT_RDWR );
                close(socket_client);
                continue;
            }

            //printf("Peer IP address: %s\n", ipstr);
            //snprintf(ipstr, INET6_ADDRSTRLEN, "217.118.95.87");

            /*GeoIP *gi = GeoIP_open(path_to_geoip_dat, GEOIP_STANDARD | GEOIP_CHECK_CACHE);

            const char *returnedCountry = NULL;

            if (gi != NULL)
            {
                returnedCountry = GeoIP_country_code_by_addr(gi, ipstr);
                GeoIP_delete(gi);
                
                if(  returnedCountry != NULL
                        &&
                        (
                             strcasecmp(returnedCountry, "UA") == 0
                          || strcasecmp(returnedCountry, "CN") == 0
                        )
                    )
                {
                    //printf("__close\n");

                    _send_data_from_socket_crypt_encode(socket_client, "SHOW_DOWN_NOW", PASS_DEF_1);

                    shutdown( socket_client, SHUT_RDWR );
                    close(socket_client);
                    continue;
                }
            }*/
            //printf("%s\n", returnedCountry);

                
                /*bool need_close = false;
                
                pth_Lock_WRITE(&hServer->rwlock__csi_tt, __LINE__, __func__);
                
                HttpServerEpoll_ConnectionStatItem *csi_t = mapStrRef_GetValue(hServer->CSI_TT, ipstr);
                
                if (csi_t != NULL)
                {
                    if( csi_t->count_connect > HTTP_SERVER_EPOLL_CONNECTION_STAT_ITEM___LIMIT_OFF_CONNECTION_COUNTER )
                    {
                        csi_t->time_add       = time(NULL) + HTTP_SERVER_EPOLL_CONNECTION_STAT_ITEM___INTERVAL_ADD_COUNTER_IN_SEC * 2;
                        csi_t->time_dec       = time(NULL);
                        csi_t->count_connect += 1;
                        
                        //printf("Peer IP address ADD_2:\t %s --> %d\n", ipstr, csi_t->count_connect);
                        //__sendDataFromSocketCryptEncode(socket_client, "SHOW_DOWN_NOW", PASS_DEF_1, NULL, NULL);
                        need_close = true;
                    }
                    else if( time(NULL) - csi_t->time_add < HTTP_SERVER_EPOLL_CONNECTION_STAT_ITEM___INTERVAL_ADD_COUNTER_IN_SEC )
                    {
                        csi_t->time_add       = time(NULL);
                        csi_t->time_dec       = time(NULL);
                        csi_t->count_connect += 1;
                        
                        //printf("Peer IP address ADD:\t %s --> %d\n", ipstr, csi_t->count_connect);
                    }
                }
                else
                {
                    HttpServerEpoll_ConnectionStatItem *csi_t = httpServerEpoll_connectionStatItem_Create();
                    
                    csi_t->time_add       = time(NULL);
                    csi_t->time_dec       = time(NULL);
                    csi_t->count_connect += 1;
                    
                    //printf("Peer IP address NEW:\t %s --> %d\n", ipstr, csi_t->count_connect);
                    
                    mapStrRef_Set(hServer->CSI_TT, ipstr, csi_t, (void (*)(void*)) &httpServerEpoll_connectionStatItem_Destroy);
                }
                
                pth_Lock_FREE(&hServer->rwlock__csi_tt, __LINE__, __func__);
                
                if( need_close )
                {
                    shutdown( socket_client, SHUT_RDWR );
                    close(socket_client);
                    continue;
                }*/
        }
        /*else
        {
            //printf("geoip data not found\n");
        }*/
        
        if ( ! not_limit_listener ) {
            found_ip = false;

            if (remoteaddr.sin_family == AF_INET) {
                struct sockaddr_in *addr_in = (struct sockaddr_in *)&remoteaddr;
                inet_ntop(AF_INET, &(addr_in->sin_addr), IPv4, INET_ADDRSTRLEN);

                for (uint32_t k = 0; k < listener_list_ips->len; k++) {
                    if (strcmp(listener_list_ips->list[k], IPv4) == 0) {
                        found_ip = true;
                        break;
                    }
                }
            }
            else if (remoteaddr.sin_family == AF_INET6) {
                struct sockaddr_in6 *addr_in6 = (struct sockaddr_in6 *)&remoteaddr;
                inet_ntop(AF_INET6, &(addr_in6->sin6_addr), IPv6, INET6_ADDRSTRLEN);

                for (uint32_t k = 0; k < listener_list_ips->len; k++) {
                    if (strcmp(listener_list_ips->list[k], IPv4) == 0) {
                        found_ip = true;
                        break;
                    }
                }
            }

            if ( ! found_ip ) {
                printf("error found_ip");
                shutdown( socket_client, SHUT_RDWR );
                close(socket_client);
                continue;
            }
        }
        
        SSL *ssl = NULL;
        
        if (hServer->mode == HTTP_SERVER_EPOLL_MODE__HTTPS) {
            /* Get an SSL handle from the context */
            if (! ( ssl = SSL_new(ctx)) ) {
                fprintf(stderr, "Could not get an SSL handle from the context\n");
                shutdown( socket_client, SHUT_RDWR );
                close(socket_client);
                continue;
            }

            /* Associate the newly accepted connection with this handle */
            if (SSL_set_fd(ssl, socket_client) == 0) {
                SSL_shutdown(ssl);
                SSL_free(ssl);
                //shutdown( socket_client, SHUT_RDWR );
                //close(socket_client);
                continue;
            }

            /* Now perform handshake */
            rc = SSL_accept(ssl);
            
            if (rc != 1) {
                fprintf(stderr, "Could not perform SSL handshake\n");
                if (rc != 0) {
                    SSL_shutdown(ssl);
                }
                
                //SSL_shutdown(ssl);
                SSL_free(ssl);
                shutdown( socket_client, SHUT_RDWR );
                close(socket_client);
                continue;
            }
            
            /* Print success connection message on the server */
            printf("SSL handshake successful with %s:%d\n", 
                    inet_ntoa(remoteaddr.sin_addr), ntohs(remoteaddr.sin_port));

        }
        
        if( __setnonblocking(socket_client) < 0)
        {
            printf("ERROR_1: setnonblocking %d\n", __LINE__);
            shutdown( socket_client, SHUT_RDWR );
            close(socket_client);
            continue;
        }
        
        if ( setsockopt(socket_client, SOL_SOCKET, SO_KEEPALIVE, &value, sizeof(value)) < 0 )
        {
            printf("ERROR_1: SO_KEEPALIVE %d\n", __LINE__);
            shutdown( socket_client, SHUT_RDWR );
            close(socket_client);
            continue;
        }

        if( setsockopt(socket_client, IPPROTO_TCP, TCP_NODELAY,  &value, sizeof(value)) < 0)
        {
            printf("ERROR_1: TCP_NODELAY %d\n", __LINE__);
            shutdown( socket_client, SHUT_RDWR );
            close(socket_client);
            continue;
        }
        
        __create_socket_data(hServer, workersIO[ index_worker ].epoll_fd, socket_client, ssl);
        //++total_clients;

        struct epoll_event event;
        // Register the new FD to be monitored by epoll.
        event.data.fd = socket_client;
        // Register for read events, disconnection events and enable edge triggered behavior for the FD.
        event.events = EPOLLIN | EPOLLRDHUP | EPOLLERR | /*EPOLLET |*/ EPOLLOUT;
        //event.events = EPOLLOUT | EPOLLIN | EPOLLRDHUP | EPOLLERR | EPOLLET;
        //event.events = EPOLLIN | EPOLLET;

        //printf("index_worker %d\n", index_worker);

        if (epoll_ctl( workersIO[ index_worker ].epoll_fd, EPOLL_CTL_ADD, socket_client, &event) == -1) {
            perror("epoll_ctl");
            printf("Аварийный выход из программы %d\n", __LINE__);
            abort();
        }
        
        /*if (errno == EPERM) 
        {
            printf("Файл назначения fd не поддерживает epoll\n");
            abort();
        }*/

        index_worker += 1;
        if( index_worker >= HTTP_SERVER_EPOLL_COUNT_EPOLL_WORKERS ) {
            index_worker = 0;
        }
    }
    
    exit:
    
        for(int f = 0; f < HTTP_SERVER_EPOLL_COUNT_EPOLL_WORKERS; f++) {
            pthread_kill(workersIO[f].th, SIGSTOP);
        }
    
        ERR_free_strings();
        EVP_cleanup();
        
        sa_Destroy( listener_list_ips );
        close( sd );
        return result;
}
///-----------------------------------------------------------------------------------------------------------------
void *thread_epoll_data_processin_worker(void *arg)
{
    char thread_name[20] = "";
    snprintf(thread_name, 20, "worker %s", HTTP_SERVER_EPOLL_VERSION);
    pthread_setname_np(pthread_self(), thread_name);
    
    HttpServerEpoll_ParameterDataProcessingWorkerThread *data_quenue = arg;
    
    while(true)
    {
        while( data_quenue->queue->len > 0 )
        {
            //========================================
            pth_Lock_WRITE( &data_quenue->rwlock__queue, __LINE__, __func__);
            
            HttpServerEpoll_EventData *firstInQueue = pa_PopFront(data_quenue->queue);
            
            pth_Lock_FREE( &data_quenue->rwlock__queue, __LINE__, __func__);
            //========================================
            pth_Lock_WRITE( &data_quenue->hs->rwlock__connection_tt, __LINE__, __func__);
            
            HttpServerEpoll_Connection *infoConnection = mapI32Ref_GetValue(data_quenue->hs->CONNECTION_TT, firstInQueue->fd);
            
            if (infoConnection != NULL) {
                pth_Lock_WRITE( &infoConnection->lock, __LINE__, __func__);
            }
            
            pth_Lock_FREE( &data_quenue->hs->rwlock__connection_tt, __LINE__, __func__);
            
            if (infoConnection == NULL) {
                httpServerEpoll_eventData_Destroy(firstInQueue);
                continue;
            }
            
            if (       infoConnection->isWebSocket
                    && infoConnection->waitLoadForWebsocket != NULL
            ) {
                HttpServerEpoll_WaitLoadData_WebSocket *findWaitLoad = infoConnection->waitLoadForWebsocket;
                
                buf_AddData(findWaitLoad->frame, firstInQueue->buffer->ptr, firstInQueue->buffer->len);
                
                WebSocket_Parse *wsParse = webSocket_ParseFrame(findWaitLoad->frame);
                webSocket_DebugPrint(wsParse);
                
                if ( wsParse != NULL )
                {
                    uint8_t typeMessage = wsParse->type;
                    bool initTypeMessage = true;
                    
                    do
                    {
                        if (wsParse->frameNotFullLoaded) {
                            break;
                        }
                        
                        if ( ! initTypeMessage) {
                            typeMessage = wsParse->type;
                        }
                        
                        if (     wsParse->isFinalFrame
                              && wsParse->type != WEBSOCKET_FRAME_TYPE__CONTINUE_FRAME
                        ) {
                            if (wsParse->type == WEBSOCKET_FRAME_TYPE__CLOSE_FRAME)
                            {
                                pa_Add(   infoConnection->sendQuenue
                                        , httpServerEpoll_Connection_SendQuenue_Create(
                                              HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__END
                                            , NULL)
                                      );
                            }
                            else
                            {
                                if (findWaitLoad->payload->len > 0)
                                {
                                    buf_AddData(findWaitLoad->payload, wsParse->payload->ptr, wsParse->payload->len);
                                    
                                    if (wsParse->type == WEBSOCKET_FRAME_TYPE__PING_FRAME) {
                                        pa_Add(   infoConnection->sendQuenue
                                                , httpServerEpoll_Connection_SendQuenue_Create(
                                                            HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__WEBSOCKET_DATA
                                                          , webSocket_MakeFrame(
                                                                          WEBSOCKET_FRAME_TYPE__PONG_FRAME
                                                                        , (uint8_t *) findWaitLoad->payload->ptr
                                                                        , findWaitLoad->payload->len
                                                                        , WEBSOCKET_FRAME__FINAL_FRAME
                                                            )
                                                )
                                        );
                                    }
                                    else {
                                        __exec_websocket(data_quenue->hs, firstInQueue->fd, findWaitLoad->type, findWaitLoad->payload);
                                    }

                                    buf_Clean(findWaitLoad->payload);
                                }
                                else {
                                    if (wsParse->type == WEBSOCKET_FRAME_TYPE__PING_FRAME) {
                                        pa_Add(   infoConnection->sendQuenue
                                                , httpServerEpoll_Connection_SendQuenue_Create(
                                                            HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__WEBSOCKET_DATA
                                                          , webSocket_MakeFrame(
                                                                          WEBSOCKET_FRAME_TYPE__PONG_FRAME
                                                                        , (uint8_t *) wsParse->payload->ptr
                                                                        , wsParse->payload->len
                                                                        , WEBSOCKET_FRAME__FINAL_FRAME
                                                            )
                                                )
                                        );
                                    }
                                    else {
                                        __exec_websocket(data_quenue->hs, firstInQueue->fd, wsParse->type, wsParse->payload);
                                    }
                                }

                                buf_RemoveFirst(findWaitLoad->frame, wsParse->endPos);

                                if (findWaitLoad->frame->len == 0) {
                                    break;
                                }

                                initTypeMessage = false;
                                webSocket_Parse_Destroy(wsParse);
                                wsParse = webSocket_ParseFrame(findWaitLoad->frame);

                                if (wsParse == NULL) {
                                    break;
                                }

                                webSocket_DebugPrint(wsParse);
                            }
                        }
                        else
                        {
                            buf_AddData(findWaitLoad->payload, wsParse->payload->ptr, wsParse->payload->len);
                            
                            buf_RemoveFirst(findWaitLoad->frame, wsParse->endPos);
                            
                            if (findWaitLoad->frame->len == 0) {
                                break;
                            }
                            
                            webSocket_Parse_Destroy(wsParse);
                            wsParse = webSocket_ParseFrame(findWaitLoad->frame);
                            
                            if (wsParse == NULL) {
                                break;
                            }
                            
                            webSocket_DebugPrint(wsParse);
                        }
                    }
                    while (true);
                }

                webSocket_Parse_Destroy(wsParse);
            }
            else if (infoConnection->isWebSocket) {
                WebSocket_Parse *wsParse = webSocket_ParseFrame(firstInQueue->buffer);
                webSocket_DebugPrint(wsParse);
                
                if ( wsParse != NULL )
                {
                    Buffer *payload = buf_Create();
                    uint8_t typeMessage = wsParse->type;
                    bool initTypeMessage = true;
                    
                    do
                    {
                        if (wsParse->frameNotFullLoaded)
                        {
                            HttpServerEpoll_WaitLoadData_WebSocket *add = httpServerEpoll_WaitLoadData_WebSocket_Create(firstInQueue->fd);
                            buf_AddData(add->frame, firstInQueue->buffer->ptr, firstInQueue->buffer->len);
                            add->type = typeMessage;

                            infoConnection->waitLoadForWebsocket = add;
                            break;
                        }
                        
                        if ( ! initTypeMessage) {
                            typeMessage = wsParse->type;
                        }
                        
                        if (       wsParse->isFinalFrame
                                && wsParse->type != WEBSOCKET_FRAME_TYPE__CONTINUE_FRAME
                        ) {
                            if (wsParse->type == WEBSOCKET_FRAME_TYPE__CLOSE_FRAME)
                            {
                                pa_Add(   infoConnection->sendQuenue
                                        , httpServerEpoll_Connection_SendQuenue_Create(
                                              HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__END
                                            , NULL)
                                      );
                            }
                            else
                            {
                                if (payload->len > 0) {
                                    buf_AddData(payload, wsParse->payload->ptr, wsParse->payload->len);
                                    
                                    if (wsParse->type == WEBSOCKET_FRAME_TYPE__PING_FRAME) {
                                        pa_Add(   infoConnection->sendQuenue
                                                , httpServerEpoll_Connection_SendQuenue_Create(
                                                            HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__WEBSOCKET_DATA
                                                          , webSocket_MakeFrame(
                                                                          WEBSOCKET_FRAME_TYPE__PONG_FRAME
                                                                        , (uint8_t *) payload->ptr
                                                                        , payload->len
                                                                        , WEBSOCKET_FRAME__FINAL_FRAME
                                                            )
                                                )
                                        );
                                    }
                                    else {
                                        __exec_websocket(data_quenue->hs, firstInQueue->fd, typeMessage, payload);
                                    }

                                    buf_Clean(payload);
                                }
                                else {
                                    if (wsParse->type == WEBSOCKET_FRAME_TYPE__PING_FRAME) {
                                        pa_Add(   infoConnection->sendQuenue
                                                , httpServerEpoll_Connection_SendQuenue_Create(
                                                            HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__WEBSOCKET_DATA
                                                          , webSocket_MakeFrame(
                                                                          WEBSOCKET_FRAME_TYPE__PONG_FRAME
                                                                        , (uint8_t *) wsParse->payload->ptr
                                                                        , wsParse->payload->len
                                                                        , WEBSOCKET_FRAME__FINAL_FRAME
                                                            )
                                                )
                                        );
                                    }
                                    else {
                                        __exec_websocket(data_quenue->hs, firstInQueue->fd, wsParse->type, wsParse->payload);
                                    }
                                }

                                buf_RemoveFirst(firstInQueue->buffer, wsParse->endPos);

                                if (firstInQueue->buffer->len == 0) {
                                    break;
                                }

                                initTypeMessage = false;

                                webSocket_Parse_Destroy(wsParse);
                                wsParse = webSocket_ParseFrame(firstInQueue->buffer);

                                if (wsParse == NULL) {
                                    break;
                                }

                                webSocket_DebugPrint(wsParse);
                            }
                        }
                        else
                        {
                            buf_AddData(payload, wsParse->payload->ptr, wsParse->payload->len);
                            
                            buf_RemoveFirst(firstInQueue->buffer, wsParse->endPos);
                            
                            if (firstInQueue->buffer->len == 0) {
                                break;
                            }
                            
                            webSocket_Parse_Destroy(wsParse);
                            wsParse = webSocket_ParseFrame(firstInQueue->buffer);
                            
                            if (wsParse == NULL) {
                                break;
                            }
                            
                            webSocket_DebugPrint(wsParse);
                        }
                    }
                    while (true);

                    if (       firstInQueue->buffer->len > 0
                            || payload->len > 0
                    ) {
                        HttpServerEpoll_WaitLoadData_WebSocket *add = httpServerEpoll_WaitLoadData_WebSocket_Create(firstInQueue->fd);
                        add->type         = wsParse->type;

                        if (firstInQueue->buffer->len > 0) {
                            buf_AddData(  add->frame, firstInQueue->buffer->ptr, firstInQueue->buffer->len);
                        }
                        
                        if (payload->len > 0) {
                            buf_AddData(  add->payload, payload->ptr, payload->len);
                        }

                        infoConnection->waitLoadForWebsocket = add;
                        break;
                    }
                    
                    buf_Destroy(payload);
                }
                
                webSocket_Parse_Destroy(wsParse);
            }
            else if (    ! infoConnection->isWebSocket
                      && infoConnection->waitLoadData != NULL
            ) {
                HttpServerEpoll_WaitLoadData *findWaitLoad = infoConnection->waitLoadData;

                buf_AddData(findWaitLoad->currentParser->body, firstInQueue->buffer->ptr, firstInQueue->buffer->len);

                if (findWaitLoad->contentLength == findWaitLoad->currentParser->body->len)
                {
                    httpParser_Build_Multipart_FormData(findWaitLoad->currentParser);
                    __exec_cmd(data_quenue->hs, firstInQueue->fd, findWaitLoad->currentParser);

                    httpServerEpoll_WaitLoadData_Destroy(infoConnection->waitLoadData);
                    infoConnection->waitLoadData = NULL;
                }
                else if (findWaitLoad->contentLength > findWaitLoad->currentParser->body->len)
                {
                    httpServerEpoll_WaitLoadData_Destroy(infoConnection->waitLoadData);
                    infoConnection->waitLoadData = NULL;
                }
            }
            else
            {
                bool waitData = false;
                HttpParser *httpParser = httpParser_Create((char*) firstInQueue->buffer->ptr, firstInQueue->buffer->len);
                
                if ( ! httpParser->haveError) {
                    httpParser_DebugPrint(httpParser);
                    
                    bool isWebSocket = httpParser_ExistHeader(httpParser, "Sec-WebSocket-Key");
                    
                    if (isWebSocket) {
                        HttpParser_HeaderValueList_Item *wsKey = httpParser_GetHeader_ByFirstText(httpParser, "Sec-WebSocket-Key");
                        
                        if (wsKey != NULL) {
                            infoConnection->isWebSocket = true;
                            
                            pa_Add(   infoConnection->sendQuenue
                                    , httpServerEpoll_Connection_SendQuenue_Create(   
                                            HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__TEXT
                                          , webSocket_CreateAnswerHandshake(wsKey->text)
                                      )
                            );
                        }
                    }
                    else {
                        HttpParser_HeaderValueList_Item *itemValue = httpParser_GetHeader_ByFirstText(httpParser, "Content-Length");

                        if (itemValue != NULL) {
                            int bodyLength = atol(itemValue->text);

                            if (httpParser->body->len < bodyLength) {
                                waitData = true;
                                HttpServerEpoll_WaitLoadData *add = httpServerEpoll_WaitLoadData_Create(firstInQueue->fd, bodyLength, httpParser);
                                       
                                infoConnection->waitLoadData = add;
                            }
                        }

                        itemValue = httpParser_GetHeader_ByFirstText(httpParser, "Expect");

                        if (itemValue != NULL)
                        {
                            if ( strcasecmp(itemValue->text, "100-continue") == 0 )
                            {
                                pa_Add(   infoConnection->sendQuenue
                                        , httpServerEpoll_Connection_SendQuenue_Create(  
                                                HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__TEXT
                                              , sbuf_CreateFromStr("HTTP/1.1 100 Continue")
                                          )
                                );

                            }
                        }
                    }
                    
                    if ( ! waitData && ! isWebSocket )
                    {
                        httpParser_Build_Multipart_FormData(httpParser);
                        __exec_cmd(data_quenue->hs, firstInQueue->fd, httpParser);
                    }
                }
                
                if ( ! waitData ) {
                    httpParser_Destroy(httpParser);
                }
            }
            
            pth_Lock_FREE( &infoConnection->lock, __LINE__, __func__);
            
            httpServerEpoll_eventData_Destroy(firstInQueue);
            u_SleepMs(5);
        }

        u_SleepMs(5);
    }

    //db_Close(thread_conn);
    pthread_exit(0);          /* terminate the thread */
}
//------------------------------------------------------------------------------
static void __create_socket_data(HttpServerEpoll *hs, int epoll_fd, int socket_id, SSL *ssl)
{
    printf("[%d] create_socket_data %d\n", __LINE__, socket_id);
    
    HttpServerEpoll_Connection *add   = httpServerEpoll_Connection_Create();
    add->epoll_fd                     = epoll_fd;
    add->socket_id                    = socket_id;
    add->timestamp_index              = dt_GetTimestampsInMilliseconds();
    add->ssl                          = ssl;
    
    pth_Lock_WRITE(&hs->rwlock__connection_tt, __LINE__, __func__);
        
        mapI32Ref_Set(hs->CONNECTION_TT, socket_id, add, (void (*)(void*)) &httpServerEpoll_Connection_Destroy);

    pth_Lock_FREE(&hs->rwlock__connection_tt, __LINE__, __func__);
    
    pth_Lock_WRITE(&hs->rwlock__stat_tt, __LINE__, __func__);
    
        HttpServerEpoll_StatSocket *st = httpServerEpoll_statSocket_Create();
        mapI32Ref_Set(hs->STAT_TT, socket_id, st, (void (*)(void*)) &httpServerEpoll_statSocket_Destroy);

    pth_Lock_FREE(&hs->rwlock__stat_tt, __LINE__, __func__);
}
//------------------------------------------------------------------------------
static void destroy_socket_data(HttpServerEpoll *hs, int socket_id, bool block)
{
    printf("[%d] destroy_socket_data %d\n", __LINE__, socket_id);
    //int uid;
    
    if(block == true) {
        pth_Lock_WRITE(&hs->rwlock__connection_tt, __LINE__, __func__);
    }
    
    HttpServerEpoll_Connection *connectionInfo = mapI32Ref_GetValue(hs->CONNECTION_TT, socket_id);
    
    if (connectionInfo != NULL) {
        pth_Lock_WRITE( &connectionInfo->lock, __LINE__, __func__);
    }
    
    pth_Lock_WRITE(&hs->rwlock__stat_tt, __LINE__, __func__);
        
        mapI32Ref_Remove(hs->STAT_TT, socket_id);
    
    pth_Lock_FREE(&hs->rwlock__stat_tt, __LINE__, __func__);
    
    /*pth_Lock_WRITE( &hs->rwlock__wait_load_data, __LINE__, __func__);
                    
        mapI32Ref_Remove(hs->WAIT_LOAD_DATA, socket_id);

    pth_Lock_FREE( &hs->rwlock__wait_load_data, __LINE__, __func__);*/
    
    if (connectionInfo != NULL) {
        epoll_ctl(connectionInfo->epoll_fd, EPOLL_CTL_DEL, socket_id, NULL);
        
        if (connectionInfo->ssl != NULL) {
            SSL_shutdown(connectionInfo->ssl);
            SSL_free(connectionInfo->ssl);
            connectionInfo->ssl = NULL;
        }
        else {
            shutdown( socket_id, SHUT_RDWR );
            close(socket_id);
        }
        
        mapI32Ref_Remove(hs->CONNECTION_TT, socket_id);
    }
    else {
        epoll_ctl(socket_id, EPOLL_CTL_DEL, socket_id, NULL);
        
        shutdown( socket_id, SHUT_RDWR );
        close(socket_id);
    }
    
    if(block == true) {
        pth_Lock_FREE(&hs->rwlock__connection_tt, __LINE__, __func__);
    }
}
//------------------------------------------------------------------------------
static void *thread_epoll_worker(void *arg)
{
    pthread_setname_np(pthread_self(), "> epoll_worker");

    HttpServerEpoll_ThreadEpollWorker *threadEpollWorker = arg;
    
    int epfd = threadEpollWorker->epoll_fd;
    int n, i;

    struct epoll_event event, current_event;
    // Buffer where events are returned.
    struct epoll_event* events = g_Callocf(HTTP_SERVER_EPOLL_MAXEVENTS, sizeof event);

    unsigned char buffer_read[ HTTP_SERVER_EPOLL_DEFAULT_BUFFER_SIZE ] = {0};
    //bool /*should_close = false,*/ done = false;

    HttpServerEpoll_ParameterDataProcessingWorkerThread *data_quenue = httpServerEpoll_parameterDataProcessingWorkerThread_Create(threadEpollWorker->hs);

    //data_quenue = (struct ParameterDataProcessingWorkerThread *) calloc(sizeof(struct ParameterDataProcessingWorkerThread), 1);

    /// +++ run thread
    pthread_attr_t pattr;
    pthread_t child;
    // set thread create attributes
    pthread_attr_init(&pattr);
    pthread_attr_setdetachstate(&pattr, PTHREAD_CREATE_DETACHED);

    pthread_create(&child, &pattr, thread_epoll_data_processin_worker, (void*) (data_quenue) );
    /// --- run_thread
    
    //int32_t error;
    //PGconn *thread_conn = db_Open();
    
    //int ret, code;
    //bool need_closeSocket = false;
    //socklen_t len = sizeof(int);
    //time_t timeNow;
    //HttpServerEpoll_StatSocket *st = NULL;

    while (true)
    {
        /*if( ! db_IsConnected(thread_conn) ) {
            printf("Connection to database failed: %d\n", __LINE__);
            
            db_Close(thread_conn);
            thread_conn = db_Open();

            sleep(1);
            continue;
        }*/
        
        n = epoll_wait(epfd, events, HTTP_SERVER_EPOLL_MAXEVENTS, -1);
        for (i = 0; i < n; i++)
        {
            current_event = events[i];
            
            /*else if (sfd == current_event.data.fd)
            {
                // We have a notification on the listening socket, which means one or more incoming connections.
                while (true)
                {
                    struct sockaddr in_addr;
                    socklen_t in_len;
                    int infd;
                    //char hbuf[NI_MAXHOST], sbuf[NI_MAXSERV];

                    in_len = sizeof in_addr;
                    // No need to make these sockets non blocking since accept4() takes care of it.
                    infd = accept4(sfd, &in_addr, &in_len, SOCK_NONBLOCK | SOCK_CLOEXEC);
                    if (infd == -1)
                    {
                        if ((errno == EAGAIN) || (errno == EWOULDBLOCK))
                        {
                            break;  // We have processed all incoming connections.
                        }
                        else
                        {
                            perror("accept");
                            break;
                        }
                    }

                    // Register the new FD to be monitored by epoll.
                    event.data.fd = infd;
                    // Register for read events, disconnection events and enable edge triggered behavior for the FD.
                    event.events = EPOLLIN | EPOLLRDHUP | EPOLLET;
                    retval = epoll_ctl(epfd, EPOLL_CTL_ADD, infd, &event);
                    if (retval == -1)
                    {
                        perror("epoll_ctl");
                        abort();
                    }

                    create_socket_data(infd);
                    ++total_clients;
                }
            }*/
            
            /*if (current_event.events & EPOLLIN) {
                printf("Ready for read");
            }
            
            if (current_event.events & EPOLLOUT) {
                printf("Ready for write");
            }*/
            
            // Ready for read
            if (current_event.events & EPOLLIN)
            {
                /*need_closeSocket = false;
                timeNow = time(NULL);
                
                pth_Lock_WRITE(&threadEpollWorker->hs->rwlock__stat_tt, __LINE__, __func__);
                
                st = mapI32Ref_GetValue(threadEpollWorker->hs->STAT_TT, current_event.data.fd);
                
                if (st != NULL) {
                    if( st->time == 0 ) { // init
                        st->time = timeNow;
                        st->count += 1;
                    }
                    else {
                        if( timeNow == st->time ) {
                            st->count += 1;
                            
                            if( st->count > 5 ) {
                                need_closeSocket = true;
                            }
                        }
                        else {
                            st->time = timeNow;
                            st->count = st->count - 1 < 0 ? 0 : st->count - 1;
                        }
                        
                        //printf("st->count: %d\n", st->count);
                    }
                }
                
                pth_Lock_FREE(&threadEpollWorker->hs->rwlock__stat_tt, __LINE__, __func__);
                
                if( need_closeSocket ) {
                    printf("close socket %d\n", __LINE__);
                    
                    //__sendDataFromSocketCryptEncode(current_event.data.fd, "SHOW_DOWN_NOW", PASS_DEF_1, NULL, NULL);
                    destroy_socket_data(threadEpollWorker->hs, current_event.data.fd, true);
                    continue;
                }*/
                
                // verify the socket is connected and doesn't return an error
                /*ret = getsockopt(events[i].data.fd, SOL_SOCKET, SO_ERROR, &code, &len);
                
                printf("%d %d\n", ret, code);
                
                //if(socket_check(events[i].data.fd) != 0)
                if ((ret || code)!= 0)
                {
                   perror("read socket_check");
                   //continue;
                }*/
                
                /*struct ReadCommand *c = read_command_crypt(current_event.data.fd, PASS_DEF_1);

                if( c->stop_socket )
                {
                    //printf("[%d] destroy_socket_data\n", __LINE__);
                    destroy_socket_data(current_event.data.fd, true);
                    continue;
                }
                else if( c->init_ok )
                {
                    _exec_cmd(current_event.data.fd, c, thread_conn);*/
                    
                    /*
                    // в очередь
                    pth_Lock_WRITE( &data_quenue->rwlock__queue, __LINE__, __func__ );

                    data_quenue->queue.push_back( c );

                    pth_Lock_FREE( &data_quenue->rwlock__queue, __LINE__, __func__ );
                     *//*
                }
                
                delete c;*/
                
                // We have data on the fd waiting to be read. Read and  display it.
                // We must read whatever data is available completely, as we are running in edge-triggered mode
                // and won't get a notification again for the same data.
                //should_close = false;
                //done = false;
                ssize_t bytes_read;
                //bool needCloseSocket = false;
                
                HttpServerEpoll_EventData *data = httpServerEpoll_eventData_Create();
                data->fd = current_event.data.fd;
                
                HttpServerEpoll_Connection *infoConnection = mapI32Ref_GetValue(threadEpollWorker->hs->CONNECTION_TT, current_event.data.fd);

                while ( true )
                {
                    if (threadEpollWorker->hs->mode == HTTP_SERVER_EPOLL_MODE__HTTPS) {
                        bytes_read = SSL_read(infoConnection->ssl, buffer_read, HTTP_SERVER_EPOLL_DEFAULT_BUFFER_SIZE);
                        
                        //printf("[%d] SSL_read: %ld, \n%s\n", threadEpollWorker->numThread, bytes_read, (char*) buffer_read);
                        
                        if (bytes_read < 0) {
                            break;
                        }
                        /*else if (bytes_read == 0 && (SSL_get_shutdown(infoConnection->ssl) & SSL_RECEIVED_SHUTDOWN)) {
                            break;
                        }*/
                        else if (bytes_read == 0) {// && (SSL_get_shutdown(infoConnection->ssl) & SSL_RECEIVED_SHUTDOWN)) {
                            /*httpServerEpoll_eventData_Destroy(data);
                            data = NULL;
                            break;*/
                            printf("[%d] destroy_socket_data\n", __LINE__);
                            destroy_socket_data(threadEpollWorker->hs, current_event.data.fd, true);
                            break;
                        }
                        
                        buf_AddData(data->buffer, buffer_read, bytes_read);
                    }
                    else {
                        bytes_read = recv(current_event.data.fd, &buffer_read, HTTP_SERVER_EPOLL_DEFAULT_BUFFER_SIZE, 0);
                    
                        //printf("[%d] bytes_read: %ld\n", threadEpollWorker->numThread, bytes_read);

                        if (bytes_read == -1) {
                            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                                // No more data to read for now
                                printf("No more data to read for now\n");
                                break;
                            } else {
                                 // Handle other errors (e.g., connection closed)
                                //perror("recv error");
                                //needCloseSocket = true;

                                printf("[%d] destroy_socket_data\n", __LINE__);
                                destroy_socket_data(threadEpollWorker->hs, current_event.data.fd, true);
                                break;
                            }
                        }
                        else if (bytes_read == 0) {
                            // Technically we don't need to handle this here, since we wait for EPOLLRDHUP. We handle it just to be sure.
                            // End of file. The remote has closed the connection.

                            //needCloseSocket = true;

                            printf("[%d] destroy_socket_data\n", __LINE__);
                            destroy_socket_data(threadEpollWorker->hs, current_event.data.fd, true);
                            //printf("wait for EPOLLRDHUP\n");
                            break;
                        }
                        else {
                            buf_AddData(data->buffer, buffer_read, bytes_read);
                            //printf("buffer len: %u\n", data->buffer->len);
                        }
                    }
                }
                
                if (data == NULL || data->buffer->len == 0) {
                    httpServerEpoll_eventData_Destroy(data);
                    continue;
                }
                
                // В очередь
                pth_Lock_WRITE( &data_quenue->rwlock__queue, __LINE__, __func__);

                //data_quenue->queue.push_back( data );
                pa_Add(data_quenue->queue, data);

                pth_Lock_FREE( &data_quenue->rwlock__queue, __LINE__, __func__);
                continue;
            }
            
            // Ready for write
            if (current_event.events & EPOLLOUT)
            {
                pth_Lock_READ(&threadEpollWorker->hs->rwlock__connection_tt, __LINE__, __func__);
                
                bool needCloseSocket = false;
                HttpServerEpoll_Connection *infoConnection = mapI32Ref_GetValue(threadEpollWorker->hs->CONNECTION_TT, current_event.data.fd);
                
                if (infoConnection != NULL) {
                    //printf("[%d] infoConnection->sendQuenue->len: %d\n", current_event.data.fd, infoConnection->sendQuenue->len);

                    if (infoConnection->sendQuenue->len > 0) {
                        HttpServerEpoll_Connection_SendQuenue *item = infoConnection->sendQuenue->list[ 0 ];

                        if (item->type == HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__TEXT) {
                            StrBuf *data = item->value;
                            
                            if (threadEpollWorker->hs->mode == HTTP_SERVER_EPOLL_MODE__HTTPS) {
                                SSL_write(infoConnection->ssl, data->buf, data->len);
                            }
                            else {
                                send(current_event.data.fd, data->buf, data->len, 0);
                            }

                            pa_Remove(infoConnection->sendQuenue, 0, false);
                        }
                        else if (item->type == HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__FILE) {

                            HttpServerEpoll_Connection_SendQuenue_SendFile *info = item->value;

                            ssize_t readCount  = pread64(info->file, info->bufferSend, HTTP_SERVER_EPOLL_SEND_BUFFER_SIZE, info->offset);

                            //printf("readCount: %ld\n", readCount);

                            if (info->pos_last > 0)
                            {
                                if (info->offset > info->pos_last)
                                {
                                    //printf("needCloseSocket: %d\n", __LINE__);
                                    //needCloseSocket = true;
                                }
                                else if ( info->offset + HTTP_SERVER_EPOLL_SEND_BUFFER_SIZE > info->pos_last )
                                {
                                    if (threadEpollWorker->hs->mode == HTTP_SERVER_EPOLL_MODE__HTTPS) {
                                        SSL_write(infoConnection->ssl, info->bufferSend, info->pos_last + 1 - info->offset);
                                    }
                                    else {
                                        send(   current_event.data.fd
                                              , info->bufferSend
                                              , info->pos_last + 1 - info->offset
                                              , 0);
                                    }
                                    //printf("countSend: %ld\n", countSend);
                                    //printf("needCloseSocket: %d\n", __LINE__);
                                    //needCloseSocket = true;
                                }
                                else {
                                    if (threadEpollWorker->hs->mode == HTTP_SERVER_EPOLL_MODE__HTTPS) {
                                        SSL_write(infoConnection->ssl, info->bufferSend, readCount);
                                    }
                                    else {
                                        send(     current_event.data.fd
                                                , info->bufferSend
                                                , readCount
                                                , 0);
                                    }
                                    
                                    /*if (countSend != readCount) {
                                        needCloseSocket = true;
                                    }*/
                                    
                                    //printf("countSend: %ld\n", countSend);
                                }
                            }
                            else {
                                if (threadEpollWorker->hs->mode == HTTP_SERVER_EPOLL_MODE__HTTPS) {
                                    SSL_write(infoConnection->ssl, info->bufferSend, readCount);
                                }
                                else {
                                    send(     current_event.data.fd
                                            , info->bufferSend
                                            , readCount
                                            , 0);
                                }

                                //printf("countSend: %ld\n", countSend);
                            }

                            info->offset += readCount;
                            //printf("info->offset: %lu\n", info->offset);

                            if (readCount == 0) {
                                //printf("needCloseSocket: %d\n", __LINE__);
                                //needCloseSocket = true;
                                pa_Remove(infoConnection->sendQuenue, 0, false);
                            }
                        }
                        else if (item->type == HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__WEBSOCKET_DATA) {
                            Buffer *data = item->value;
                            
                            if (threadEpollWorker->hs->mode == HTTP_SERVER_EPOLL_MODE__HTTPS) {
                                printf("SSL_write: %d\n", SSL_write(infoConnection->ssl, data->ptr, data->len));
                            }
                            else {
                                send(current_event.data.fd, data->ptr, data->len, 0);
                            }

                            pa_Remove(infoConnection->sendQuenue, 0, false);
                        }
                        else if (item->type == HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__END) {
                            needCloseSocket = true;
                            pa_Remove(infoConnection->sendQuenue, 0, false);
                            //printf("[%d] destroy_socket_data\n", __LINE__);
                            //destroy_socket_data(threadEpollWorker->hs, current_event.data.fd, true);
                        }
                    }
                }
                
                pth_Lock_FREE(&threadEpollWorker->hs->rwlock__connection_tt, __LINE__, __func__);
                
                if (needCloseSocket) {
                    printf("destroy_socket_data needCloseSocket: %d %d\n", current_event.data.fd, __LINE__);
                    destroy_socket_data(threadEpollWorker->hs, current_event.data.fd, true);
                }
                
                //printf("EPOLLOUT [%d], line: %d\n", current_event.data.fd, __LINE__);
                
                /*if (checkSocketError(current_event.data.fd, &error) != 0) 
                {
                    //printf("EPOLLOUT [%d] destroy_socket_data\n", __LINE__);
                    
                    //printf("[%d] destroy_socket_data\n", __LINE__);
                    destroy_socket_data(current_event.data.fd, true);
                    //continue;
                }*/
            }
            
            if (current_event.events & (EPOLLRDHUP | EPOLLHUP)) //socket closed, delete and create a new one
            {
                // Stream socket peer closed connection, or shut down writing half of connection.
                // We still to handle disconnection when read()/recv() return 0 or -1 just to be sure.
                //printf("Closed connection on descriptor vis EPOLLRDHUP %d\n", current_event.data.fd);
                // Closing the descriptor will make epoll remove it from the set of descriptors which are monitored.
                //close(current_event.data.fd);
                
                //epoll_ctl(epfd, EPOLL_CTL_DEL, events[i].data.fd, NULL);

                printf("[%d] destroy_socket_data\n", __LINE__);
                destroy_socket_data(threadEpollWorker->hs, current_event.data.fd, true);
                //--total_clients;
            }
            
            /*if (current_event.events & EPOLLERR)
            {
               //perror("epoll");
               //continue;
            }*/
        }
    }

    httpServerEpoll_ThreadEpollWorker_Destroy(threadEpollWorker);
    printf("stop thread_epoll_worker");
    free(events);
    //delete data_quenue;
    pthread_exit(0);
}
//------------------------------------------------------------------------------
static bool __parseRangeHeader(   const char *contentrangecstr
                                , int64_t *rangefirst
                                , int64_t *rangelast
                                , int *replycode
                                , int64_t filesize
) {
    if (contentrangecstr == NULL) {
        *rangefirst = -1;
        *rangelast  = -1;
        *replycode  = 200;
        return true;
    }
    
    // Handle RANGE query
    bool bad = false;
    char *idx_equally = strchr(contentrangecstr, '=');

    if (idx_equally == NULL) {
        return false;
    }
    
    if (strncmp(contentrangecstr, "bytes", idx_equally - contentrangecstr) != 0) {
        *replycode = 416;
        bad = true;
        return false;
    }

    char *seek = idx_equally + 1;
    char *find_separate = strchr(seek, ',');

    if (find_separate != NULL) {
        // - Range header contains set, not supported at the moment
        bad = true;
    }
    else {
        // Determine first and last bytes of requested range
        char *idx_dash = strchr(seek, '-');

        //printf("idx_dash: '%s'\n", idx_dash);

        if (idx_dash == NULL) {
            return false;
        }

        *rangefirst = -1;
        char *first = ustr_StrNewLimit(seek, idx_dash - seek);
        //printf("first: '%s'\n", first);
        if (strlen(first) > 0) {
            *rangefirst = strtoll(first, NULL, 10);
        }
        free(first);
        
        *rangelast = -1;
        char *second = ustr_StrNew(idx_dash + 1);
        //printf("second: '%s'\n", second);
        if (strlen(second) > 0) {
            *rangelast = strtoll(second, NULL, 10);
        }
        free(second);
        
        //printf("*rangefirst: %ld, *rangelast: %ld\n", *rangefirst, *rangelast);
        
        // Check sanity of range request
        if (filesize == -1) {
            bad = true;  // - No length (live)
        }
        else if (*rangefirst == -1 && *rangelast == -1) {
            bad = true;  // - Invalid input
        }
        else if (*rangefirst >= (int64_t)filesize) {
            bad = true;
        }
        else if (*rangelast >= (int64_t)filesize) {
            if (*rangefirst == -1)
            {
                // If the entity is shorter than the specified
                // suffix-length, the entire entity-body is used.
                *rangelast = filesize - 1;
            }
            else
            {
                bad = true;
            }
        }
    }

    if (bad) {
        // Send 416 - Запрошенный диапазон не может быть выполнен
        *replycode = 416;
        return false;
    }

    // Convert wildcards into actual values
    if (*rangefirst != -1 && *rangelast == -1) {
        // "100-" : byte 100 and further
        *rangelast = filesize - 1;
    }
    else if (*rangefirst == -1 && *rangelast != -1) {
        // "-100" = last 100 bytes
        *rangefirst = filesize - *rangelast;
        *rangelast = filesize - 1;
    }

    // Reply is sent when content is avail
    *replycode = 206;
    return true;
}
//------------------------------------------------------------------------------
static void __exec_websocket(HttpServerEpoll *hs, int socket, uint8_t type, Buffer *payload)
{
    pth_Lock_READ(&hs->rwlock__connection_tt, __LINE__, __func__);

    HttpServerEpoll_Connection *infoConnection = mapI32Ref_GetValue(hs->CONNECTION_TT, socket);
    
    StrBuf *sendData = sbuf_CreateFromStr("OK_2");

    pa_Add(   infoConnection->sendQuenue
            , httpServerEpoll_Connection_SendQuenue_Create(
                        HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__WEBSOCKET_DATA
                      , webSocket_MakeFrame(
                                      WEBSOCKET_FRAME_TYPE__TEXT_FRAME
                                    , (uint8_t *) sendData->buf
                                    , sendData->len
                                    , WEBSOCKET_FRAME__FINAL_FRAME
                        )
            )
    );
    
    sbuf_Destroy(sendData);

    pth_Lock_FREE(&hs->rwlock__connection_tt, __LINE__, __func__);
}
//------------------------------------------------------------------------------
static void __exec_cmd(HttpServerEpoll *hs, int socket, HttpParser *httpParser)
{
    // Check exist file
    char *publicFolder    = httpServerEpoll_GetSettingByHost(hs, httpParser->host, "public-folder");
    char *fullPathToFile  = ustr_StrNewTwoStr(publicFolder, httpParser->url);

    //printf("httpParser->url: '%s'\n", httpParser->url );
    //printf("fullPathToFile: '%s' %d\n", fullPathToFile, uf_IsFile(fullPathToFile) && uf_FileExists(fullPathToFile) );
    //printf("strstr(httpParser->url, \"..\") == NULL: %d\n", strstr(httpParser->url, "..") == NULL ? 1 : 0 );
    
    if (       publicFolder != NULL 
           &&  strstr(httpParser->url, "..") == NULL
           &&  uf_IsFile(fullPathToFile)
           &&  uf_FileExists(fullPathToFile)
    ) {
        HttpServerEpoll_Connection_SendQuenue_SendFile *info = httpServerEpoll_Connection_SendQuenue_SendFile_Create();
        
        info->fullPathToFile = ustr_StrNew(fullPathToFile);
        
        struct stat b;

        if (stat(fullPathToFile, &b) == 0 ) {
            info->fileSize               = b.st_size;
            info->file_time_last_modified = b.st_mtime;
        }
        
        char *content_range_value = ustr_StrNew("bytes ");

        /*MapSS_Iterator *Iterator = mapStrStr_Iterator_Create(httpParser->headers);
        MapSSNodePair *item = mapStrStr_Iterator_GetNext(Iterator);

        while (item != NULL) {
            if (strcasecmp(item->key, "range") == 0) {
                info->range_file = true;
                info->range_parse = __parseRangeHeader(item->value, &info->pos_first, &info->pos_last, &info->res_code, info->fileSize);
                break;
            }

            item = mapStrStr_Iterator_GetNext(Iterator);
        }

        mapStrStr_Iterator_Destroy(Iterator);*/
        
        if (info->range_file == true && info->range_parse && info->res_code == 206) {
            //fseek(fp, pos_first, SEEK_SET);

            char _tmp_str[70];
            snprintf(_tmp_str, 70, "Content-Range: bytes %ld-%ld/%lu\r\n", info->pos_first, info->pos_last, info->fileSize);
            
            free(content_range_value);
            content_range_value = ustr_StrNew(_tmp_str);
            
            info->offset = info->pos_first;
        }
        
        char *content_type  = ustr_StrNew("application/octet-stream"); // default
        const char *ext     = ustr_GetFilenameExt(fullPathToFile);

        if (mapStrStr_Exist(hs->ext_content_type, ext)) {
            free(content_type);
            content_type = ustr_StrNew(mapStrStr_GetStr(hs->ext_content_type, ext));
        }
        
        info->content_type = content_type;
        
        char str_time[100];
        time_t t = info->file_time_last_modified;
        struct tm *_tm = localtime(&t);
        strftime(str_time, 99, "%a, %d %b %Y %T %z", _tm);

        //printf("path: '%s', content_type: '%s'\n", path, content_type);

        StrBuf *header = NULL;
        
        //if (! (info->range_file == true && info->range_parse && info->res_code == 206)) {
            header = sbuf_Create();
            sbuf_AddByFmt(    header
                            , "HTTP/1.1 %d %s\r\n"
                            , ((info->range_file == true && info->range_parse && info->res_code == 206) ? 206 : 200)
                            , ((info->range_file == true && info->range_parse && info->res_code == 206) ? "Partial Content" : "OK")
            );

            sbuf_AddStr(header, "Accept-Ranges: bytes\r\n");
            sbuf_AddByFmt(header, "Last-Modified: %s\r\n", str_time);
            
            if (info->range_file == true && info->range_parse && info->res_code == 206) {
                sbuf_AddByFmt(header, "Content-Length: %lu\r\n", info->fileSize - info->pos_first);
            }
            else {
                sbuf_AddByFmt(header, "Content-Length: %lu\r\n", info->fileSize);
            }
            sbuf_AddByFmt(header, "Content-Type: %s\r\n", content_type);
            sbuf_AddStr(header, "Connection: close\r\n");
            sbuf_AddByFmt(    header
                            , "%s\r\n"
                            , (
                                    info->range_file == true 
                                 && info->range_parse && info->res_code == 206
                             ) 
                             ? content_range_value 
                             : ""
            );
            
            printf("%s\n", header->buf);
        //}

        //free(content_type);
        free(content_range_value);
        
        info->file = open(fullPathToFile, O_RDWR, 0644);
        info->bufferSend = g_Mallocf(HTTP_SERVER_EPOLL_SEND_BUFFER_SIZE);
        
        pth_Lock_READ(&hs->rwlock__connection_tt, __LINE__, __func__);

        HttpServerEpoll_Connection *infoConnection = mapI32Ref_GetValue(hs->CONNECTION_TT, socket);
        
        //if (! (info->range_file == true && info->range_parse && info->res_code == 206)) {
            pa_Add(infoConnection->sendQuenue, httpServerEpoll_Connection_SendQuenue_Create(HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__TEXT, header));
        //}
        pa_Add(infoConnection->sendQuenue, httpServerEpoll_Connection_SendQuenue_Create(HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__FILE, info));
        
        pth_Lock_FREE(&hs->rwlock__connection_tt, __LINE__, __func__);
        
    }
    else {
        HttpServerEpoll_HostSettings *settings = mapStrRef_GetValue(hs->setting_by_host, httpParser->host);
        HttpServerEpoll_Connection *infoConnection = mapI32Ref_GetValue(hs->CONNECTION_TT, socket);
        
        if (settings == NULL) {
            BuilHttp* builResponse = bildHttp_Create();
            bildHttp_AddFirstHeader(builResponse, 404, "Error");
            bildHttp_AddHeader(builResponse, "Connection", "close");
            bildHttp_AddEndHeaders(builResponse);
            bildHttp_AddBody(builResponse, "Not found");
            
            StrBuf *sendData = builResponse->buf;
            builResponse->buf = NULL;
            
            pa_Add(infoConnection->sendQuenue, httpServerEpoll_Connection_SendQuenue_Create(HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__TEXT, sendData));
            
            bildHttp_Destroy(builResponse);
            return;
        }
        
        uint8_t methodValue  = httpServerEpoll_getStrMethod(httpParser->method);
        bool foundallback    = false;
        
        bool matchRegEx;
        regmatch_t *groups;
        int reti;

        for (uint32_t i = 0; i < settings->list_http_server_callback->len; i++) {

            HttpServerEpoll_Callback *item = settings->list_http_server_callback->list[i];
            PArray *groups_regex_matched = NULL;

            //printf("item->pattern: '%s'\n", item->pattern);
            matchRegEx = false;
            groups = NULL;

            if (     item->type == HTTP_SERVER_EPOLL_CALLBACK_ITEM_TYPE__REGEX
                 &&  item->isRegexCompiled
            ) {
                //regex_t regex;
                //regmatch_t pmatch[30];

                //int reti = regcomp(&item->regex, item->pattern, REG_EXTENDED);
                //if (reti == 0) {
                    size_t ngroups = item->regex.re_nsub + 1;
                    groups = malloc(ngroups * sizeof(regmatch_t));

                    reti = regexec(&item->regex, httpParser->url, ngroups, groups, 0);

                    matchRegEx = reti != REG_NOMATCH;
                    //printf("'%s', reti: %d, matchRegEx == %d\n", httpParser->url, reti, matchRegEx ? 1 : 0);

                    if (! matchRegEx) {
                        char errorBuf[50];
                        regerror(reti, &item->regex, errorBuf, 50);
                        //printf("Regex match failed: %s\n", errorBuf);
                    }
                    else {
                        //printf("re_nsub: %ld\n", regex.re_nsub);
                        groups_regex_matched = pa_Create(NULL);
                        
                        for (size_t nmatched = 0; nmatched < ngroups; nmatched++) {
                            pa_Add(   groups_regex_matched
                                    , ustr_StrNewLimit(   httpParser->url + groups[ nmatched ].rm_so
                                                        , groups[ nmatched ].rm_eo - groups[ nmatched ].rm_so)
                            );
                        }
                    }

                    free(groups);
                    //regfree(&regex);
                //}
                /*else {
                    char errorBuf[50];
                    regerror(reti, &regex, errorBuf, 50);
                    printf("Error regcomp: '%s' (%s)\n", errorBuf, errorBuf);
                }*/
            }

            //printf("host: %s\n", httpParser->host);
            //printf("url: %s\n", httpParser->url);

            if (
                   /*(    strcmp(item->host, "*") == 0
                     || strcmp(item->host, httpParser->host) == 0
                   )
                && */methodValue == item->method
                && (
                        (
                            item->type == HTTP_SERVER_EPOLL_CALLBACK_ITEM_TYPE__STRING
                         && strcmp(item->pattern, httpParser->url) == 0
                        )
                        || (
                            item->type == HTTP_SERVER_EPOLL_CALLBACK_ITEM_TYPE__REGEX
                         && matchRegEx
                        )
                )
            ) {
                foundallback = true;
                
                item->fun(hs, socket, httpParser, groups_regex_matched);

                if (groups_regex_matched != NULL) {
                    pa_Destroy(groups_regex_matched, true);
                }
                break;
            }
            
            if (groups_regex_matched != NULL) {
                pa_Destroy(groups_regex_matched, true);
            }
        }
        
        if ( ! foundallback ) {
            
            if (settings->callback_404 != NULL) {
                HttpServerEpoll_Callback404* item404 = settings->callback_404;
                item404->fun(hs, socket, httpParser);
            }
            else {
                BuilHttp* builResponse = bildHttp_Create();
                bildHttp_AddFirstHeader(builResponse, 404, "Error");
                bildHttp_AddHeader(builResponse, "Connection", "close");
                bildHttp_AddEndHeaders(builResponse);
                bildHttp_AddBody(builResponse, "Not found");

                StrBuf *sendData = builResponse->buf;
                builResponse->buf = NULL;

                pa_Add(infoConnection->sendQuenue, httpServerEpoll_Connection_SendQuenue_Create(HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__TEXT, sendData));
                pa_Add(infoConnection->sendQuenue, httpServerEpoll_Connection_SendQuenue_Create(HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__END, NULL));

                bildHttp_Destroy(builResponse);
            }
        }
    }
}
//------------------------------------------------------------------------------
/** устанавливает неблокирующий режим для указанного сокета */
static int __setnonblocking( int sock )
{
    int opts = fcntl(sock,F_GETFL);
    if (opts < 0)
    {
        perror("fcntl(F_GETFL)");
        return -1;
    }

    opts = (opts | O_NONBLOCK);

    if( fcntl(sock,F_SETFL,opts) < 0 )
    {
        perror("fcntl(F_SETFL)");
        return -1;
    }
    return 0;
}
//------------------------------------------------------------------------------
bool  httpServerEpoll_HaveError(HttpServerEpoll *hs)
{
    if (hs == NULL) {
        return false;
    }
    
    return hs->e_error != HTTP_SERVER_EPOLL_ERROR__NO_ERROR;
}
//------------------------------------------------------------------------------
char *httpServerEpoll_GetErrorStr(HttpServerEpoll *hs)
{
    if (hs == NULL) {
        return NULL;
    }
    
    switch(hs->e_error) {
        case HTTP_SERVER_EPOLL_ERROR__ERROR_BIND: 
            return "Error bind 3";
            return "Error accept";
        case HTTP_SERVER_EPOLL_ERROR__ERROR_LISTEN:
            return "Error listen";
        case HTTP_SERVER_EPOLL_ERROR__THE_CERTIFICATE_FILE_COULD_NOT_BE_UPLOADED:
            return "Error certificate file could not be uploaded";
        case HTTP_SERVER_EPOLL_ERROR__THE_KEY_FILE_COULD_NOT_BE_UPLOADED:
            return "Error key file could not be uploaded";
        default: 
            return "No error";
    }
}
//------------------------------------------------------------------------------
void httpServerEpoll_SetSettingByHost(HttpServerEpoll *hs, const char *hostName, const char *key, const char *value)
{
    if (mapStrRef_Exist(hs->setting_by_host, hostName)) {
        HttpServerEpoll_HostSettings *settings = mapStrRef_GetValue(hs->setting_by_host, hostName);
        
        mapStrStr_Set(settings->settings_key_value, key, value);
    }
    else {
        HttpServerEpoll_HostSettings *settings = httpServerEpoll_HostSettings_Create(hostName);
        mapStrStr_Set(settings->settings_key_value, key, value);
        
        mapStrRef_Set(hs->setting_by_host, hostName, settings, (void (*)(void*)) &httpServerEpoll_HostSettings_Destroy);
    }
}
//------------------------------------------------------------------------------
char *httpServerEpoll_GetSettingByHost(HttpServerEpoll *hs, const char *hostName, const char *key)
{
    if (hs == NULL) {
        return NULL;
    }
    
    if (mapStrRef_Exist(hs->setting_by_host, hostName)) {
        
        HttpServerEpoll_HostSettings *settings = mapStrRef_GetValue(hs->setting_by_host, hostName);
        
        if (settings != NULL) {
            return mapStrStr_GetStr(settings->settings_key_value, key);
        }
    }
    
    return NULL;
}
//------------------------------------------------------------------------------
void httpServerEpoll_AddCallback(HttpServerEpoll *hs, const char *hostName, HttpServerEpoll_Callback *value)
{
    if (hs == NULL) {
        return;
    }
    
    if (mapStrRef_Exist(hs->setting_by_host, hostName)) {
        HttpServerEpoll_HostSettings *settings = mapStrRef_GetValue(hs->setting_by_host, hostName);;
        
        pa_Add(settings->list_http_server_callback, value);
    }
    else {
        HttpServerEpoll_HostSettings *settings = httpServerEpoll_HostSettings_Create(hostName);
        
        pa_Add(settings->list_http_server_callback, value);
        
        mapStrRef_Set(hs->setting_by_host, hostName, settings, (void (*)(void*)) &httpServerEpoll_Callback_Destroy);
    }
}
//------------------------------------------------------------------------------
void httpServerEpoll_AddCallback404(HttpServerEpoll *hs, const char *hostName, HttpServerEpoll_Callback404* value)
{
    if (hs == NULL) {
        return;
    }
    
    if (mapStrRef_Exist(hs->setting_by_host, hostName)) {
        HttpServerEpoll_HostSettings *settings = mapStrRef_GetValue(hs->setting_by_host, hostName);;
        
        if (settings->callback_404 != NULL) {
            httpServerEpoll_Callback404_Destroy(settings->callback_404);
        }
        
        settings->callback_404 = value;
    }
    else {
        HttpServerEpoll_HostSettings *settings = httpServerEpoll_HostSettings_Create(hostName);
        
        settings->callback_404 = value;
        
        mapStrRef_Set(hs->setting_by_host, hostName, settings, (void (*)(void*)) &httpServerEpoll_HostSettings_Destroy);
    }
}
//------------------------------------------------------------------------------
const uint8_t httpServerEpoll_getStrMethod(char *method)
{
    if (strcmp(method, "GET") == 0) {
        return HTTP_SERVER_EPOLL_REQUEST_METHODS__GET;
    }
    else if (strcmp(method, "OPTIONS") == 0) {
        return HTTP_SERVER_EPOLL_REQUEST_METHODS__OPTIONS;
    }
    else if (strcmp(method, "HEAD") == 0) {
        return HTTP_SERVER_EPOLL_REQUEST_METHODS__HEAD;
    }
    else if (strcmp(method, "POST") == 0) {
        return HTTP_SERVER_EPOLL_REQUEST_METHODS__POST;
    }
    else if (strcmp(method, "PUT") == 0) {
        return HTTP_SERVER_EPOLL_REQUEST_METHODS__PUT;
    }
    else if (strcmp(method, "DELETE") == 0) {
        return HTTP_SERVER_EPOLL_REQUEST_METHODS__DELETE;
    }
    else if (strcmp(method, "TRACE") == 0) {
        return HTTP_SERVER_EPOLL_REQUEST_METHODS__TRACE;
    }
    else if (strcmp(method, "PATCH") == 0) {
        return HTTP_SERVER_EPOLL_REQUEST_METHODS__PATCH;
    }
    else if (strcmp(method, "LINK") == 0) {
        return HTTP_SERVER_EPOLL_REQUEST_METHODS__LINK;
    }
    else if (strcmp(method, "UNLINK") == 0) {
        return HTTP_SERVER_EPOLL_REQUEST_METHODS__UNLINK;
    }
    
    return HTTP_SERVER_EPOLL_REQUEST_METHODS__UNKNOWN;
}
//------------------------------------------------------------------------------