#ifndef SECRETS_H
#define SECRETS_H

#include <Arduino.h>
#include <ConectividadeESP32.h>

extern const char* BROKER;
extern const int PORTA_BROKER; 
extern const char* CLIENT_ID;

extern const uint32_t INTERVALO_ENVIO_MS;

extern const char* NOME_PORTAL;                                   
extern const char* SENHA_PORTAL;  

extern const char* REDE_WIFI;
extern const char* SENHA_WIFI;

extern const char* ID_AR;

extern const char* CERT_CA;
extern const char* CERT_DISPOSITIVO;
extern const char* CERT_CHAVE;

#define BASE_TOPICO "senai134/bowser"

extern const char *TOPICO_PUB[];

extern const char *TOPICO_SUB[];

extern ConfigTopicos topicos;

extern ConfigWiFi minhaRede; 

extern const uint8_t QNT_FALHAS_ABRIR_PORTAL;                            
extern const uint32_t TEMPO_PORTAL_SEG;   

extern const int PINO_BOOT;
extern const uint32_t TEMPO_BOTAO_ABRIR_PORTAL_MS;

extern const int pinoBotaoPower;
extern const int pinoBotaoTempUp;
extern const int pinoBotaoTempDown;

extern const int pinLedInfra;
extern const int pinSensorDHT;

extern const int pinLedVermelho;
extern const int pinLedVerde;

extern const char* certAPI;

#endif