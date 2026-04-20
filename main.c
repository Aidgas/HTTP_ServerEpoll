/* 
 * File:   main.c
 * Author: sk
 *
 * Created on October 7, 2025, 7:09 PM
 */

#define _XOPEN_SOURCE 600

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#define _POSIX_C_SOURCE 201112L

#include <pthread.h>

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <signal.h>
#include <locale.h>

#include "include/utils/utils_string.h"
#include "include/http_server_epoll/http_server_epoll.h"
#include "include/utils/templates.h"

#include "include/crypt/base64.h"

//char *hostLocalhost = "*";
//StrBuf *template__pageMain = NULL;

char *g_PathMain = NULL;
char *g_PathToPublic = NULL;
char *g_PathToTemplates = NULL;

//------------------------------------------------------------------------------
static void __fn_exit()
{
    free(g_PathMain);
    free(g_PathToPublic);
    free(g_PathToTemplates);
    
    ustr_freeMapperUtf();
}

static void __sigpipe_handler(int signal) { }

static void __init(char **argv) 
{
    srand (time(NULL));
    
    atexit(__fn_exit);
    setlocale(LC_ALL, "en_EN.UTF-8");
    setlocale(LC_TIME, "ru_RU.UTF-8");
    setlocale(LC_CTYPE, "ru_RU.UTF-8");
    
    //signal(SIGPIPE, SIG_IGN); // Please don't use function signal, it's obsolete.
    sigset_t blockedSignal; 
    sigemptyset(&blockedSignal);    
    sigaddset(&blockedSignal, SIGPIPE);
    //sigaddset(&blockedSignal, SIGTERM);
    
    if (pthread_sigmask(SIG_BLOCK, &blockedSignal, NULL) != 0) {
        return;
    }
    
    struct sigaction sh;
    struct sigaction osh;

    sh.sa_handler = &__sigpipe_handler; //Can set to SIG_IGN
    // Restart interrupted system calls
    sh.sa_flags = SA_RESTART;

    // Block every signal during the handler
    sigemptyset(&sh.sa_mask);

    if (sigaction(SIGPIPE, &sh, &osh) < 0) {
        return;
    }

    
    char *p;
    char tm_pstr[512] = "";

    if(!(p = strrchr(argv[0], '/')))
    {
        if (getcwd(tm_pstr, sizeof(tm_pstr)) == NULL) {
            perror("error getcwd 1\n");
            abort();
        }
    }
    else
    {
        char path_save[512] = "";

        *p = '\0';
        if (getcwd(path_save, sizeof(path_save)) == NULL) {
            perror("error getcwd 2\n");
            abort();
        }
        
        if (chdir(argv[0]) == -1) {
            perror("error chdir 1\n");
            abort();
        }
        
        if (getcwd(tm_pstr, sizeof(tm_pstr)) == NULL) {
            perror("error getcwd 3\n");
            abort();
        }
        
        if (chdir(path_save) == -1) {
            perror("error chdir 1\n");
            abort();
        }
    }
    
    g_PathMain             = ustr_FromFmt("%s/../../SERVER", tm_pstr);
    g_PathToPublic         = ustr_FromFmt("%s/public", g_PathMain);
    g_PathToTemplates      = ustr_FromFmt("%s/templates", g_PathMain);
    
    char pathToUnicodeData[546];
    snprintf(pathToUnicodeData, 546, "%s/UnicodeData.txt", g_PathMain);
    
    ustr_initMapperUtf(pathToUnicodeData);
    
    pth_LockInit();
}
//------------------------------------------------------------------------------
static void __pageMain(HttpServerEpoll *hs, int socket, HttpParser *httpParser, PArray *groups_regex_matched)
{
    char *publicFolder              = httpServerEpoll_GetSettingByHost(hs, "localhost", "templates-folder");
    
    char *pathToTpl                 = ustr_StrNewTwoStr(publicFolder, "/index.html.tpl");
    char *pathToTpl_ProcessLoading  = ustr_StrNewTwoStr(publicFolder, "/process_loading.html.tpl");
    
    BuildTemplates* tplProcessLoading  = tpls_Create(pathToTpl_ProcessLoading);
    BuildTemplates* tplPage  = tpls_Create(pathToTpl);
    
    
    char *dateTime = dt_DateTimeFromFmt("%B, %d:%m:%Y %H:%M (%Z)");
    tpls_ReplaceAll(tplPage, "{DATE_TIME}", dateTime);
    tpls_ReplaceAll(tplPage, "{TITLE}", "Каналы");
    tpls_ReplaceAll(tplPage, "{SECTION_NAME}", "Каналы");
    tpls_ReplaceAll(tplPage, "{PROCESS_LOADING}", tpls_GetValue(tplProcessLoading));
    
    free(dateTime);
    free(pathToTpl);
    free(pathToTpl_ProcessLoading);
    
    BuilHttp *builResponse = bildHttp_Create();
    bildHttp_AddFirstHeader(builResponse, 200, "OK");
    bildHttp_AddHeader(builResponse, "Content-Type", "text/html;charset=utf-8");
    bildHttp_AddHeaderIntValue(builResponse, "Content-Length", tplPage->strBuf->len);
    bildHttp_AddHeader(builResponse, "Connection", "close");
    bildHttp_AddEndHeaders(builResponse);
    bildHttp_AddBody(builResponse, tpls_GetValue(tplPage));
    
    StrBuf *sendData = builResponse->buf;
    builResponse->buf = NULL;
    
    HttpServerEpoll_Connection *infoConnection = mapI32Ref_GetValue(hs->CONNECTION_TT, socket);
    
    pa_Add(infoConnection->sendQuenue, httpServerEpoll_Connection_SendQuenue_Create(HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__TEXT, sendData));
    
    bildHttp_Destroy(builResponse);
    
    tpls_Destroy(tplPage);
    tpls_Destroy(tplProcessLoading);
}
//------------------------------------------------------------------------------
static void __pageUploader(HttpServerEpoll *hs, int socket, HttpParser *httpParser, PArray *groups_regex_matched)
{
    httpParser_DebugPrint(httpParser);
    uf_FilePutContent_BufferR("/home/sk/__Projects__/HTTP_ServerEpoll/dist/Debug/GNU-Linux/1.txt", httpParser->body);
    
    BuilHttp *builResponse = bildHttp_Create();
    bildHttp_AddFirstHeader(builResponse, 200, "OK");
    bildHttp_AddHeader(builResponse, "Content-Type", "text/html;charset=utf-8");
    bildHttp_AddHeader(builResponse, "Connection", "close");
    bildHttp_AddEndHeaders(builResponse);
    bildHttp_AddBody(builResponse, "OK");
    
    StrBuf *sendData = builResponse->buf;
    builResponse->buf = NULL;
    
    HttpServerEpoll_Connection *infoConnection = mapI32Ref_GetValue(hs->CONNECTION_TT, socket);
    
    pa_Add(infoConnection->sendQuenue, httpServerEpoll_Connection_SendQuenue_Create(HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__TEXT, sendData));
    pa_Add(infoConnection->sendQuenue, httpServerEpoll_Connection_SendQuenue_Create(HTTP_SERVER_EPOLL_SEND_QUENUE_TYPE__END, NULL));
    
    bildHttp_Destroy(builResponse);
}
//------------------------------------------------------------------------------
int main(int argc, char** argv)
{
    /*
     * Test base64
     * 
     * char *text = "Test text check work base64 +/8 88 8 454549758690808*&%%^$%$&$";
    printf("      text: '%s' (%ld)\n", text, strlen(text));
    
    size_t output_length = 0;
    char *res_1 = base64_Encode( (unsigned char*) text, strlen(text), &output_length);
    printf("[%ld] res_1: '%s' (%ld)\n", output_length, res_1, strlen(res_1));
    
    unsigned char *res_2 = base64_Decode(res_1, strlen(res_1), &output_length);
    
    char *new = g_Mallocf(output_length + 1);
    memcpy(new, res_2, output_length);
    new[ output_length ] = '\0';
    printf("[%ld] res_2: '%s' (%ld)\n", output_length, new, strlen(new));
    
    printf("== %s \n", strcmp(new, text) == 0 ? "yes" : "no");
    
    free(new);
    free(res_1);
    free(res_2);
    return 0;*/
    
    __init(argv);
    
    char *pathToCertFile    = ustr_FromFmt("%s/SSL/server.crt", g_PathMain);
    char *pathToKeyFile     = ustr_FromFmt("%s/SSL/server.key", g_PathMain);
    
    printf("path_to_public: %s\n", g_PathToPublic);
    printf("ssl cert: %s\n", pathToCertFile);
    printf("ssl key:  %s\n", pathToKeyFile);
    
    HttpServerEpoll *server = httpServerEpoll_Create(
              8089
            , HTTP_SERVER_EPOLL_MODE__HTTPS
            , "*"
            , pathToCertFile
            , pathToKeyFile
            , 1024);
    
    if (server == NULL) {
        goto exit;
    }
    
    char host[] = "localhost";
    
    httpServerEpoll_SetSettingByHost(server, host, "public-folder",    g_PathToPublic);
    httpServerEpoll_SetSettingByHost(server, host, "templates-folder", g_PathToTemplates);
    
    if(httpServerEpoll_HaveError(server)) {
        printf("%s\n", httpServerEpoll_GetErrorStr(server));
        httpServerEpoll_Destroy(server);
        return 1;
    }
    
    httpServerEpoll_AddCallback(
        server
      , host
      , httpServerEpoll_Callback_Create(
              HTTP_SERVER_EPOLL_REQUEST_METHODS__GET
            , HTTP_SERVER_EPOLL_CALLBACK_ITEM_TYPE__STRING
            , "/"
            , __pageMain)
    );
    
    httpServerEpoll_AddCallback(
        server
      , host
      , httpServerEpoll_Callback_Create(
              HTTP_SERVER_EPOLL_REQUEST_METHODS__POST
            , HTTP_SERVER_EPOLL_CALLBACK_ITEM_TYPE__STRING
            , "/uploader"
            , __pageUploader)
    );
    
    httpServerEpoll_Run(server);
    
    httpServerEpoll_Destroy(server);
    
    exit:
        free(pathToCertFile);
        free(pathToKeyFile);
        return (EXIT_SUCCESS);
}

