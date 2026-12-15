#ifndef DHT_H
#define DHT_H
#include <Arduino.h>
#include <DHTesp.h>
#include "LcdApi.h"

extern DHTesp dhtSensor;

extern unsigned long tempoInicialLeituraSensor;
extern const unsigned long tempoEntreLeituraSensor;

void leituraSensor();

#endif