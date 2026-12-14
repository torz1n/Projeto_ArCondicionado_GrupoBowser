#ifndef LCD_H
#define LCD_H

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <HTTPClient.h>

extern LiquidCrystal_I2C lcd;

extern const String enderecoAPI;

extern int temperaturaExterna;
extern bool temperaturaExternaValida;

extern float temperaturaSala;
extern int ultimaTemperaturaSalva;

void mostrarTemperaturaExterna();
void limparLinha(int linha);
void atualizarLinhaTemperaturas();
String requestClimaAPI(String codigo);
bool atualizarClimaExterno();

#endif