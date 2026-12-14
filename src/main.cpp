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
#include "Conectividade.h"
#include "ntp.h"                   

//! ====================================================== CONFIG OBJETOS BOTÃO ===================================================
Botao botaoPower(pinoBotaoPower);
Botao botaoAumentar(pinoBotaoTempUp);
Botao botaoDiminuir(pinoBotaoTempDown);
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