#ifndef NTP_H
#define NTP_H

#include <Arduino.h>

extern const char* FUSO_HORARIO;
extern const char* SERVIDOR_NTP_1;
extern const char* SERVIDOR_NTP_2;
extern const time_t TS_MINIMO;

time_t tempoAgora_posix(); 

#endif