#include <Arduino.h>
#include <ArduinoJson.h>
#include <ConectividadeESP32.h>
#include <IRremoteESP8266.h>
#include <ir_Fujitsu.h>
#include <IRsend.h>
#include <Botao.h>
#include <Preferences.h>

void iniciarConexao();
void aoConectarWiFi();
void aoDesconectarWiFi();
void LigarEDesligar();
void AumentarTemperatura();

//! ======================================================= PORTAL =======================================================
#define NOME_PORTAL "Portal_Bowser"        //? Nome da rede para configurar o WiFi
#define SENHA_PORTAL nullptr               //? Ponteiro vazio -> Sem senha
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3; //? Quantidade de tentativas de conexao para abrir o portal automaticamente
const uint32_t TEMPO_PORTAL_SEG = 120;     //? Quantidade de tempo que o portal fica aberto

//! ===================================================== BROKER MQTT =====================================================
#define BROKER "a2b1z6oq86vqfn-ats.iot.us-east-1.amazonaws.com" // DOMAIN
#define PORTA_BROKER 8883
#define CLIENT_ID "esp32-bowser"
#define BASE_TOPICO "senai134/heitor"
#define CERT_CA "/certs/AmazonRootCA1.pem"
#define CERT_DISPOSITIVO "/certs/certificate.pem.crt"
#define CERT_CHAVE "/certs/private.pem.key"
const uint32_t INTERVALO_ENVIO_MS = 5000LU;

//! ================================================= RELOGIOS ===========================================================
#define FUSO_HORARIO "<-03>3"
#define SERVIDOR_NTP_1 "pool.ntp.org"
#define SERVIDOR_NTP_2 "time.google.com"
const time_t TS_MINIMO = 1767225600LL; //? 1.767.225.600 -> 01/01/2026 00:00

//! ================================================ TOPICO GLOBAIS ======================================================
//? A biblioteca so guarda o endereco
const char *TOPICO_PUB[] = {
    BASE_TOPICO "/telemetria", //? indice 0 -> envia os dados
    BASE_TOPICO "/resposta"    //? indice 1 -> confirma o comando
};

const char *TOPICO_SUB[] = {
    BASE_TOPICO "/comando" //? indice 0 -> recebe o comando
};

//? Informa a biblioteca sobre onde estao os topicos e suas quantidades
ConfigTopicos topicos = {TOPICO_PUB, 2, TOPICO_SUB, 1};

//! ====================================================== HARDWARE ======================================================
const int PINO_BOOT = 0;
const uint32_t TEMPO_BOTAO_ABRIR_PORTAL_MS = 3000; //? Quando o botao for apertado por 3s abre o portal

const int pinoBotaoTempUp = 4;
const int pinoBotaoTempDown = 15;

const int pinoBotaoPower = 15;
const int pinLedInfra = 4;

//! ====================================================== CONFIG OBJETO(S) AR ====================================================
IRFujitsuAC ar(pinLedInfra);

//! ====================================================== CONFIG OBJETOS BOTÃO ===================================================
Botao botaoPower(pinoBotaoPower);
Botao botaoAumentar(pinoBotaoTempUp);
Botao botaoDiminuir(pinoBotaoTempDown);

//! ======================================================= CONFIG OBJETO PREFERENCES =============================================
Preferences preferences;

int ultimaTemperaturaSalva = preferences.getInt("ultimaTemperatura", 23);

void setup()
{
  ar.begin();
  Serial.begin(115200);
  ar.setModel(ARRAH2E);

  ar.setMode(kFujitsuAcModeCool);
  // ar.setTemp(23);
  ar.setFanSpeed(kFujitsuAcFanAuto);

  preferences.begin("ar", false);
  bool estadoAnteriorAntesDeCair = preferences.getBool("power", false);
  Serial.printf("Estado salvo: %s\n", estadoAnteriorAntesDeCair ? "ligado" : "desligado");
}

void loop()
{
  botaoPower.atualizar();

  if (botaoPower.pressionou()) // só age quando houve clique
    LigarEDesligar();
  if (botaoAumentar.pressionou())
    AumentarTemperatura();
    //TODO Função DiminuirTemperatura();
}

void LigarEDesligar()
{
  static bool estadoPower = preferences.getBool("power", false);
  estadoPower ? ar.on() : ar.off();

  ultimaTemperaturaSalva = preferences.getInt("ultimaTemperatura", 23);
  ar.setTemp(ultimaTemperaturaSalva);

  ar.send();                                 // 3º: envia
  preferences.putBool("power", estadoPower); // 4º: salva
  Serial.println(estadoPower ? "Enviado: LIGAR" : "Enviado: DESLIGAR");

  estadoPower = !estadoPower;
  preferences.putBool("power", estadoPower);
}

void AumentarTemperatura()
{
  int temperaturaAtualizada = 0;

  ar.setTemp(ultimaTemperaturaSalva + 1);
  temperaturaAtualizada = ar.getTemp();
  ar.send();

  ultimaTemperaturaSalva = temperaturaAtualizada;
  preferences.putInt("ultimaTemperatura", temperaturaAtualizada);
}