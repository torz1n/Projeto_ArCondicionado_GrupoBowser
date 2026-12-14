#include "ntp.h"

const char* FUSO_HORARIO = "<-03>3";
const char* SERVIDOR_NTP_1 = "pool.ntp.org";
const char* SERVIDOR_NTP_2 = "time.google.com";
const time_t TS_MINIMO = 1767225600LL; //? 1.767.225.600 -> 01/01/2026 00:00

time_t tempoAgora_posix() 
{
  time_t agora = time(nullptr);

  if (agora < TS_MINIMO)
    return 0;

  return agora;
}