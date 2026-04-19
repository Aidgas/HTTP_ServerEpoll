/* 
 * File:   DateTime.h
 * Author: sk
 *
 * Created on February 3, 2024, 10:09 AM
 */

#ifndef DATETIME_H
#define DATETIME_H

#define _GNU_SOURCE /* for tm_gmtoff and tm_zone */

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#include "../global.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 
 Вернет дату в указанном формате. Результат надо освободить (free)

 %a 	Сокращённое название дня недели * 	Thu
 %A 	Полное название дня недели   * 	Thursday
 %b 	Сокращённое название месяца * 	Aug
 %B 	Полное название месяца * 	August
 %c 	Представление даты и времени * 	Thu Aug 30 14:08:30 2012
 %d 	День месяца (1 — 31) 	 30
 %H 	Представление часов в 24-х часовом формате 	15
 %I 	Представление часов в 12-ти часовом формате 	03
 %j 	День в году (001-365) 	 215
 %m 	Номер месяца (01-12) 	 08
 %M 	Минуты (00-59) 	 14
 %p 	Обозначение AM(после полуночи и до обеда) или PM(после обеда и до полуночи) 	 PM
 %S 	Секунды  (00-61) 	 12
 %U 	Номер недели, первый день недели — воскресенье (0 — 53) 	 15
 %w 	Номер дня недели, начиная с воскресенья (0 — 6) 	 4
 %W 	Номер недели, первый день недели — понедельник (0 — 53) 	 20
 %x 	Представление даты * 	08/30/12
 %X 	представление времени * 	14:35:08
 %y 	Год, последние две цифры 	12
 %Y 	Год, полная запись 	2012
 %Z 	Название или аббревиатура временной зоны 	GMT
 %% 	Символ процента 	%
*/
char     *dt_DateTimeFromFmt(char *format);

uint32_t  dt_GetUnixTimestamp();
uint64_t  dt_GetTimestampsInMilliseconds();
uint64_t  dt_GetTimestampsInMilliseconds_2();
uint64_t  dt_GetTimestampsInNanoseconds();

long int  dt_GetTimeZoneOffsetInSeconds();

/* Need free result */
char     *dt_GetTimeZoneName();

#ifdef __cplusplus
}
#endif

#endif /* DATETIME_H */

