#include <Arduino.h>
#include <ArduinoJson.h>
#include <DHTesp.h>
#include <ConectividadeESP32.h>
#include <IRremoteESP8266.h>
#include <ir_Fujitsu.h>
#include <IRsend.h>
#include <Botao.h>
#include <Preferences.h>
#include "LcdApi.h"
#include "secrets.h"
#include "arCondicionado.h"

void iniciarConexao();
void aoConectarWiFi();
void aoDesconectarWiFi();
void aoConectarMQTT();
void aoDesconectarMQTT();
void aoReceberMensagemMQTT(const char *topico, const String &mensagem);
void tratarJsonComando(const String &mensagem);

//! ======================================================= PORTAL =======================================================

ConfigWiFi minhaRede = ConfigWiFi{REDE_WIFI, {SENHA_WIFI}}; 
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3;                            
const uint32_t TEMPO_PORTAL_SEG = 120;                                

//! ===================================================== BROKER MQTT =====================================================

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

const int pinoBotaoPower = 15;
const int pinoBotaoTempUp = 16;
const int pinoBotaoTempDown = 17;

const int pinLedInfra = 4;
const int pinSensorDHT = 13;

const int pinLedVermelho = 5;
const int pinLedVerde = 18;

//! ====================================================== ESTADO GLOBAL ==================================================
bool estadoLedVerde = LOW;
bool estadoLedVermelho = LOW;
bool wifiConectado = false; 

//! ====================================================== CONFIG OBJETOS BOTÃO ===================================================
Botao botaoPower(pinoBotaoPower);
Botao botaoAumentar(pinoBotaoTempUp);
Botao botaoDiminuir(pinoBotaoTempDown);

//! ======================================================= CONFIG OBJETO PREFERENCES =============================================
Preferences preferences;


//! ======================================================= CONFIG OBJETO DHT22 =================================================
DHTesp dhtSensor;

void setup()
{
  Serial.begin(115200); 

  //? Abre a memoria ANTES de ler qualquer valor dela
  preferences.begin("ar", false);
  estadoPower = preferences.getBool("power", false);
  ultimaTemperaturaSalva = preferences.getInt("ultimaTemperatura", 23);
  ultimaTemperaturaSalva = constrain(ultimaTemperaturaSalva, kFujitsuAcMinTemp, kFujitsuAcMaxTemp);
  Serial.printf("Estado salvo: %s | Temperatura salva: %d\n", estadoPower ? "ligado" : "desligado", ultimaTemperaturaSalva);


  pinMode(pinLedVermelho, OUTPUT);
  pinMode(pinLedVerde, OUTPUT);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Conectando WiFi");
  mostrarTemperaturaExterna(); //? com a funcao aqui é possivel mostrar no lcd Externa: --
  atualizarLinhaTemperaturas(); //? do ar e do sensor

  botaoAumentar.iniciar();
  botaoDiminuir.iniciar();
  botaoPower.iniciar();

  ar.begin();
  ar.setModel(ARRAH2E);
  ar.setMode(kFujitsuAcModeCool);
  ar.setFanSpeed(kFujitsuAcFanAuto);
  ar.setTemp(ultimaTemperaturaSalva);

  dhtSensor.setup(pinSensorDHT, DHTesp::DHT22);

  iniciarConexao();
}

void loop()
{
  conectividade.update();

  botaoPower.atualizar();
  botaoAumentar.atualizar();
  botaoDiminuir.atualizar();

  if (botaoPower.pressionou())
    LigarEDesligar();
  if (botaoAumentar.pressionou())
    AumentarTemperatura();
  if (botaoDiminuir.pressionou())
    DiminuirTemperatura();

  //? LED verde pisca SO enquanto nao esta conectado ao WiFi
  const unsigned long intervaloParaPiscarLedVerde = 1000;
  static unsigned long tempoInicialPiscarLedVerde = 0;

  if (!wifiConectado && millis() - tempoInicialPiscarLedVerde >= intervaloParaPiscarLedVerde)
  {
    estadoLedVerde = !estadoLedVerde;
    digitalWrite(pinLedVerde, estadoLedVerde);
    tempoInicialPiscarLedVerde = millis();
  }

  //? Leitura do DHT22 a cada 2s
  static unsigned long tempoInicialLeituraSensor = 0;
  const unsigned long tempoEntreLeituraSensor = 2000;

  if (millis() - tempoInicialLeituraSensor >= tempoEntreLeituraSensor)
  {
    tempoInicialLeituraSensor = millis(); //? sem isso, o sensor era lido em TODA volta do loop

    TempAndHumidity dataTempUmid = dhtSensor.getTempAndHumidity();

    if (dhtSensor.getStatus() != DHTesp::ERROR_NONE)
    {
      Serial.printf("Erro na leitura: %s\n\r", dhtSensor.getStatusString());
    }
    else
    {
      Serial.printf("Temperatura: %.1f °C | Umidade: %.1f %%\n\r", dataTempUmid.temperature, dataTempUmid.humidity);

      if (dataTempUmid.temperature != temperaturaSala) //? fica verificando se a temp do sensor mudou
      {
        temperaturaSala = dataTempUmid.temperature;
        atualizarLinhaTemperaturas();
      }
    }
  }

  static unsigned long ultimaAtualizacaoClima = 0;
  static bool primeiraConsulta = true;
  const unsigned long intervaloClima = 10UL * 60UL * 1000UL; //? 10 minutos

  if (wifiConectado && (primeiraConsulta || millis() - ultimaAtualizacaoClima >= intervaloClima))
  {
    primeiraConsulta = false;
    ultimaAtualizacaoClima = millis();

    if (atualizarClimaExterno())
      mostrarTemperaturaExterna();
  }
}

void aoConectarWiFi()
{
  wifiConectado = true;

  estadoLedVerde = HIGH;
  estadoLedVermelho = LOW;
  digitalWrite(pinLedVerde, estadoLedVerde);
  digitalWrite(pinLedVermelho, estadoLedVermelho);

  limparLinha(0);
  limparLinha(1);
  lcd.setCursor(0, 0);
  lcd.print("WiFi Conectado");

 
  configTzTime(FUSO_HORARIO, SERVIDOR_NTP_1, SERVIDOR_NTP_2);
}

void aoDesconectarWiFi()
{
  wifiConectado = false;

  estadoLedVermelho = HIGH;
  digitalWrite(pinLedVermelho, estadoLedVermelho);

  limparLinha(0);
  limparLinha(1);
  lcd.setCursor(0, 0);
  lcd.print("WiFi Desconectado");
  lcd.setCursor(0, 1);
  lcd.print("Tentando reconectar");
}

void aoConectarMQTT()
{
  Serial.printf("Conectado ao broker %s:%d como %s\n\r", BROKER, PORTA_BROKER, CLIENT_ID);
}

void aoDesconectarMQTT()
{
  Serial.printf("Broker desconectado - as mensagens vão ser salvas em fila\n\r");
}

void aoReceberMensagemMQTT(const char *topico, const String &mensagem)
{
  Serial.printf("Recebido em: %s: %s\n\r", topico, mensagem.c_str());

  if (strcmp(topico, TOPICO_SUB[0]) == 0) //? so trata o topico de comando
    tratarJsonComando(mensagem);
}

time_t tempoAgora_posix() 
{
  time_t agora = time(nullptr);

  if (agora < TS_MINIMO)
    return 0;

  return agora;
}

void iniciarConexao()
{
  conectividade.definirPortalAutomatico(true, NOME_PORTAL, SENHA_PORTAL, QNT_FALHAS_ABRIR_PORTAL);

  //? Registrar a funcao chamada todas que o WiFi conecta
  conectividade.registrarCallbackWiFiConectado(aoConectarWiFi);

  //? Resgistra na funcao chamada quando a conexao que existia cai
  conectividade.registrarCallbackWiFiDesconectado(aoDesconectarWiFi);

  //? Resgista a funcao chamada quando o MQTT e conectado
  conectividade.registrarCallbackMQTTConectado(aoConectarMQTT);

  //? Resgista a funcao chamada quando o MQTT e desconectado
  conectividade.registrarCallbackMQTTDesconectado(aoDesconectarMQTT);

  conectividade.configurarStatus(BASE_TOPICO "/status");

  conectividade.registrarCallbackMensagem(aoReceberMensagemMQTT);

  ConfigAWS configuracaoAWS = {BROKER, PORTA_BROKER, CLIENT_ID, CERT_CA, CERT_DISPOSITIVO, CERT_CHAVE};
  conectividade.beginAWS(WIFI_SALVO, {configuracaoAWS}, topicos);
}

void tratarJsonComando(const String &mensagem)
{
  JsonDocument doc; 
  DeserializationError erro = deserializeJson(doc, mensagem);

  if (erro)
  {
    Serial.printf("Erro ao interpretar o JSON: %s\n\r", erro.c_str());
    return; 
  }

  const char *id = doc["id_arCondicionado"] | "";
  Serial.printf("Comando recebido (id_arCondicionado: '%s')\n\r", id);

  int executados = 0;

  if (doc["ligado"].is<bool>())
  {
    if (DefinirPower(doc["ligado"].as<bool>()))
      executados++;
  }
  else if (doc["alternar"] | false)
  {
    if (LigarEDesligar())
      executados++;
  }

  if (doc["aumentar"] | false)
  {
    if (AumentarTemperatura())
      executados++;
  }

  if (doc["diminuir"] | false)
  {
    if (DiminuirTemperatura())
      executados++;
  }

  if (executados == 0)
  {
    Serial.println("Nenhum comando executado: sem confirmacao");
    return;
  }

  JsonDocument doc2;
  doc2["id_arCondicionado"] = ID_AR;
  doc2["temperatura"] = ultimaTemperaturaSalva; //? numero
  doc2["ligado"] = estadoPower;

  String saida;
  serializeJson(doc2, saida);
  Serial.printf("resposta (handshake): %s\n\r", saida.c_str());
  conectividade.publicar(TOPICO_PUB[1], saida);
}