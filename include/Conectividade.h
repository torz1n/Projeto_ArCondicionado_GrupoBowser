#ifndef CONECTIVIDADE_H
#define CONECTIVIDADE_H
#include <LiquidCrystal_I2C.h>
#include <Arduino.h>
#include <ConectividadeESP32.h>
#include "secrets.h"
#include "ntp.h"
#include <ArduinoJson.h>
#include "arCondicionado.h"
#include "LcdApi.h"

//! ====================================================== ESTADO GLOBAL ==================================================
extern bool estadoLedVerde;
extern bool estadoLedVermelho;
extern bool wifiConectado; 

void aoConectarWiFi();
void aoDesconectarWiFi();
void aoConectarMQTT();
void aoDesconectarMQTT();
void aoReceberMensagemMQTT(const char *topico, const String &mensagem);
void iniciarConexao();
void tratarJsonComando(const String &mensagem);

#endif