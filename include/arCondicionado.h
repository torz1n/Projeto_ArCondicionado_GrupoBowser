#ifndef ARCONDICIONADO_H
#define ARCONDICIONADO_H

#include "IRremoteESP8266.h"
#include <ir_Fujitsu.h>
#include <IRsend.h>
#include <Preferences.h>

extern bool estadoPower;
extern const int pinLedInfra;

extern IRFujitsuAC ar;
extern Preferences preferences;

bool LigarEDesligar();
bool AumentarTemperatura();
bool DiminuirTemperatura();
bool AjustarTemperatura(int passo);
bool DefinirPower(bool novoEstado);

#endif