#include "secrets.h"

const char* BROKER = "a2iryx2sibomfx-ats.iot.us-east-1.amazonaws.com";
const int PORTA_BROKER = 8883;
const char* CLIENT_ID = "esp32-bowser";

const uint32_t INTERVALO_ENVIO_MS = 5000LU;

const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3;                            
const uint32_t TEMPO_PORTAL_SEG = 120;   

const char* NOME_PORTAL = "Portal_Bowser";                                   
const char* SENHA_PORTAL = nullptr;  

const char* REDE_WIFI = "SENAI EDUCACIONAL";
const char* SENHA_WIFI = "info@134";

const char* ID_AR = "id_arCondicionado";

const char* CERT_CA = "/certs/AmazonRootCA1.pem";
const char* CERT_DISPOSITIVO = "/certs/certificate.pem.crt";
const char* CERT_CHAVE = "/certs/private.pem.key";

const char *TOPICO_PUB[] = {
    BASE_TOPICO "/telemetria", 
    BASE_TOPICO "/resposta"
};

const char *TOPICO_SUB[] = {
    BASE_TOPICO "/comando"
};

const int PINO_BOOT = 0;
const uint32_t TEMPO_BOTAO_ABRIR_PORTAL_MS = 3000; //? Quando o botao for apertado por 3s abre o portal
const int pinoBotaoPower = 15;
const int pinoBotaoTempUp = 16;
const int pinoBotaoTempDown = 17;
const int pinLedInfra = 4;
const int pinSensorDHT = 13;
const int pinLedVermelho = 5;
const int pinLedVerde = 18;

//? Informa a biblioteca sobre onde estao os topicos e suas quantidades
ConfigTopicos topicos = {TOPICO_PUB, 2, TOPICO_SUB, 1};

ConfigWiFi minhaRede = ConfigWiFi{REDE_WIFI, {SENHA_WIFI}}; 