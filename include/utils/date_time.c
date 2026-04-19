#include "date_time.h"

char *dt_DateTimeFromFmt(char *format)
{
    time_t rawtime;
    struct tm * timeinfo;
    char *buffer = calloc(256, 1);
    
    if (! buffer) {
        perror("error callocf\n");
        abort();
    }

    time (&rawtime);
    timeinfo = localtime(&rawtime);

    strftime(buffer, 256, format, timeinfo);
    return buffer;
}

uint32_t dt_GetUnixTimestamp()
{
    return (unsigned) time(NULL);
}

uint64_t dt_GetTimestampsInMilliseconds()
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (((long long) tv.tv_sec ) * 1000) + (tv.tv_usec / 1000);
}

uint64_t dt_GetTimestampsInMilliseconds_2()
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

uint64_t  dt_GetTimestampsInNanoseconds()
{
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    uint64_t ns = (((uint64_t)ts.tv_sec) * 1000) + (uint64_t)ts.tv_nsec;
    return ns;
}

long int dt_GetTimeZoneOffsetInSeconds()
{
    time_t t = time(NULL);
    struct tm lt = {0};
    localtime_r(&t, &lt);

    return lt.tm_gmtoff;
}

char *dt_GetTimeZoneName()
{
    time_t t = time(NULL);
    struct tm lt = {0};
    localtime_r(&t, &lt);

    size_t len = strlen(lt.tm_zone);
    char *result = g_Mallocf(len + 1);
    memcpy(result, lt.tm_zone, len);
    
    result[len] = '\0';
    return result;
}