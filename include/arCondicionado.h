#ifndef ARCONDICIONADO_H
#define ARCONDICIONADO_H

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