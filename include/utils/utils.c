#include "utils.h"

//------------------------------------------------------------------------------
bool u_IsDoubleEq(double a, double b)
{
    return ((a - b) < EPSILON) && ((b - a) < EPSILON);
}
//------------------------------------------------------------------------------
bool u_IsDoubleGt(double a, double b)
{
    return a > b + EPSILON;
}
//------------------------------------------------------------------------------
bool u_IsDoubleLt(double a, double b)
{
    return a < b - EPSILON;
}
//------------------------------------------------------------------------------
bool u_IsDoubleGe(double a, double b)
{
    return a > b - EPSILON;
}
//------------------------------------------------------------------------------
bool u_IsDoubleLe(double a, double b)
{
    return a < b + EPSILON;
}
//------------------------------------------------------------------------------
bool u_IsHexChar(char ch)
{
    return   (ch >= '0' && ch <= '9')
          || (ch >= 'a' && ch <= 'f')
          || (ch >= 'A' && ch <= 'F');
}
//------------------------------------------------------------------------------
uint16_t u_Crc16(uint8_t const *data, size_t size)
{
    uint16_t crc = 0;
    uint8_t k;
    while (size--) { 
        crc ^= *data++; 
        for (k = 0; k < 8; k++) {
            crc = crc & 1 ? (crc >> 1) ^ 0xa001 : crc >> 1;
        }
    }
    return crc;
}
//------------------------------------------------------------------------------
/* https://gist.github.com/orlp/3551590 */
int64_t u_IPow(int64_t base, uint8_t exp) {
    static const uint8_t highest_bit_set[] = {
        0, 1, 2, 2, 3, 3, 3, 3,
        4, 4, 4, 4, 4, 4, 4, 4,
        5, 5, 5, 5, 5, 5, 5, 5,
        5, 5, 5, 5, 5, 5, 5, 5,
        6, 6, 6, 6, 6, 6, 6, 6,
        6, 6, 6, 6, 6, 6, 6, 6,
        6, 6, 6, 6, 6, 6, 6, 6,
        6, 6, 6, 6, 6, 6, 6, 255, // anything past 63 is a guaranteed overflow with base > 1
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,
    };

    int64_t result = 1;

    switch (highest_bit_set[exp]) {
        case 255: // we use 255 as an overflow marker and return 0 on overflow/underflow
            if (base == 1) {
                return 1;
            }

            if (base == -1) {
                return 1 - 2 * (exp & 1);
            }

            return 0;
        case 6:
            if (exp & 1) result *= base;
            exp >>= 1;
            base *= base;
        case 5:
            if (exp & 1) result *= base;
            exp >>= 1;
            base *= base;
        case 4:
            if (exp & 1) result *= base;
            exp >>= 1;
            base *= base;
        case 3:
            if (exp & 1) result *= base;
            exp >>= 1;
            base *= base;
        case 2:
            if (exp & 1) result *= base;
            exp >>= 1;
            base *= base;
        case 1:
            if (exp & 1) result *= base;
        default:
            return result;
    }
}
//------------------------------------------------------------------------------
void u_SleepMs(unsigned long microseconds)
{
    struct timespec timeout0;
    struct timespec timeout1;
    struct timespec* tmp;
    struct timespec* t0 = &timeout0;
    struct timespec* t1 = &timeout1;

    t0->tv_sec = microseconds / 1000;
    t0->tv_nsec = (microseconds % 1000) * (1000 * 1000);

    while(nanosleep(t0, t1) == -1)
    {
        if(errno == EINTR)
        {
            tmp = t0;
            t0 = t1;
            t1 = tmp;
        }
        else
            return;
    }
    return;
}
//------------------------------------------------------------------------------
bool u_IsUint8IsInInterval(int64_t value)
{
    return value >= 0 && value <= UINT8_MAX;
}
//------------------------------------------------------------------------------
char *u_GetUuid()
{
    char v[] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};
    //8 dash 4 dash 4 dash 4 dash 12
    static char buf[37] = {0};

    //gen random for all spaces because lazy
    for(int i = 0; i < 36; ++i) {
        buf[i] = v[rand()%16];
    }

    //put dashes in place
    buf[8] = '-';
    buf[13] = '-';
    buf[18] = '-';
    buf[23] = '-';

    //needs end byte
    buf[36] = '\0';
    
    
    uint32_t len_src = strlen(buf);
    char *result = (char *) g_Mallocf(len_src + 1);
    memcpy(result, buf, len_src);
    result[len_src] = '\0';
    
    return result;
}
//------------------------------------------------------------------------------
/*
 * 128 бит - uuid (16 байт)
 */
char *u_GetUuid_TNS_4x8()
{
    char buffer[ 16 ] = {0};
    
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    uint64_t ns = ( (((uint64_t)ts.tv_sec) * 1000) + (uint64_t)ts.tv_nsec );
    
    memcpy(buffer, &ns, 8);
    
    char ch;
    static char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    
    for (uint8_t i = 0; i < 10; i++) {
        ch = charset[ rand() % 62 ];
        memcpy(buffer + 6 + i, &ch, 1);
    }
    
    const char * hex = "0123456789ABCDEF";
    char *result = g_Mallocf(35 + 1);
    
    for (uint8_t i = 0, j = 0; i < 16; i++) {
        ch = hex[(buffer[i] & 0xF0) >> 4];
        memcpy(result + j, &ch, 1); j++;
        
        ch = hex[buffer[i] & 0xF];
        memcpy(result + j, &ch, 1); j++;
        
        if (j == 8 || j == 17 || j == 26) {
            ch = '-';
            memcpy(result + j, &ch, 1); j++;
        }
    }
    
    result[ 35 ] = '\0';
    return result;
}
//------------------------------------------------------------------------------
char *u_Uint64_ToBits(uint64_t v)
{
    char *result = g_Mallocf(64 + 1);
    
    for (uint8_t i = 0; i < 64; i++) {
        result[i] = '0';
    }
    
    result[64] = '\0';
    
    int bits_index = 63;
    while ( v > 0 ) {
       result[bits_index--] = (v & 1) ? '1' : '0';
       v = ( v >> 1);
    }
    
    return result;
}
//------------------------------------------------------------------------------