/* 
 * File:   pthread_lock.h
 * Author: sk
 *
 * Created on 9 ноября 2024 г., 09:47
 */

#ifndef PTHREAD_LOCK_H
#define PTHREAD_LOCK_H

//#define _XOPEN_SOURCE         500            // pread64
//#define _LARGEFILE64_SOURCE   1              // pread64

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <pthread.h>
#include <stdint.h>
#include <unistd.h>

#include "date_time.h"
#include "utils_string.h"
#include "ptr_array.h"
#include "map/map_u64_ref.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PTHREAD_LOCK__DETECT_DEADLOCKS                1
#define PTHREAD_LOCK__EXIT_IN_DEADLOCKS               1
    
#define PTHREAD_LOCK__TYPE_LOCK_READ                  1
#define PTHREAD_LOCK__TYPE_LOCK_WRITE                 1

#define PTHREAD_LOCK__MAX_LIMIT_WAIT_IN_MS            1500
#define PTHREAD_LOCK__MAX_LIMIT_WAIT_STEP_IN_MS       500
#define PTHREAD_LOCK__MAX_LIMIT_COUNT_LOCK            200


void pth_LockInit();
int pth_Lock_READ(pthread_rwlock_t *lock, uint32_t lineSource, const char *fileName);
int pth_Lock_WRITE(pthread_rwlock_t *lock, uint32_t lineSource, const char *fileName);
int pth_Lock_FREE(pthread_rwlock_t *lock, uint32_t lineSource, const char *fileName);
    

#ifdef __cplusplus
}
#endif

#endif /* PTHREAD_LOCK_H */

