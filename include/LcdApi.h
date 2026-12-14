#ifndef LCD_H
#define LCD_H

#include <Arduino.h>

extern LiquidCrystal_I2C lcd;

extern const String enderecoAPI = "https://wttr.in/Sao+Caetano+do+Sul?m&lang=pt&format=";

extern int temperaturaExterna = 0;            //? PARA O LCD
extern bool temperaturaExternaValida = false; //? PARA O LCD

extern float temperaturaSala = 0;
extern int ultimaTemperaturaSalva = 23; //? so o valor padrao; o valor real e lido da flash no setup()

void mostrarTemperaturaExterna();
void limparLinha(int linha);
void atualizarLinhaTemperaturas();
String requestClimaAPI(String codigo);
bool atualizarClimaExterno();

#endif