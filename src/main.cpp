#include <Arduino.h>
#include <Botao.h>
#include "LcdApi.h"
#include "secrets.h"
#include "arCondicionado.h"
#include "Conectividade.h"
#include "ntp.h" 
#include "dht.h"                  

Botao botaoPower(pinoBotaoPower);
Botao botaoAumentar(pinoBotaoTempUp);
Botao botaoDiminuir(pinoBotaoTempDown);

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

  leituraSensor();

  static unsigned long ultimaAtualizacaoClima = 0;
  static bool primeiraConsulta = true;
  const unsigned long intervaloClima = 10UL * 60UL * 1000UL; //? 10 minutos

  if (wifiConectado && tempoAgora_posix() != 0 && (primeiraConsulta || millis() - ultimaAtualizacaoClima >= intervaloClima))
  {
    primeiraConsulta = false;
    ultimaAtualizacaoClima = millis();

    if (atualizarClimaExterno())
      mostrarTemperaturaExterna();
  }
}