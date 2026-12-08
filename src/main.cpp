#include <Arduino.h>
#include <IRremoteESP8266.h>
#include <ir_Fujitsu.h>
#include <IRsend.h>
#include <Botao.h>

void aoConectarWiFi ();
void aoDesconectarWiFi ();

const int pinoBotaoPower = 5;
const int pinoBotaoTempUp = 4;
const int pinoBotaoTempDown = 15;

const int pinLedInfra = 7;

const int pinLedVermelho = 5;
const int pinLedVerde = 6;
bool estadoLedVerde = LOW;
bool estadoLedVermelho = LOW;

IRFujitsuAC ar(pinLedInfra);
Botao botaoPower(pinoBotaoPower);
Botao botaoAumentar(pinoBotaoTempUp);
Botao botaoDiminuir(pinoBotaoTempDown);

void setup() {
  ar.begin();
  Serial.begin(115200);
  ar.setModel(ARRAH2E);

  pinMode(pinLedVermelho, OUTPUT);
  pinMode(pinLedVerde, OUTPUT);
}

void loop() 
{
  LigarEDesligar();

  //todo Enquanto estiver conectando com o WiFi
  const int intervaloParaPiscarLedVerde = 1000;
  static unsigned long tempoInicialPiscarLedVerde = 0;
  
  if (millis() > tempoInicialPiscarLedVerde + intervaloParaPiscarLedVerde)
  {
    // if (NÃO CONECTADO)
      estadoLedVerde = !estadoLedVerde;
    //else if (CONECTADO)
      // estadoLedVerde = LOW;

    estadoLedVermelho = LOW;
    digitalWrite(pinLedVermelho, estadoLedVermelho);
    
    digitalWrite(pinLedVerde, estadoLedVerde);
    tempoInicialPiscarLedVerde = millis();
  }
}

void LigarEDesligar()
{
  static bool salvarEstadoPower = true; //Usar a Preferences para salvar essa variavél.
  salvarEstadoPower ? ar.on() : ar.off();
  ar.send();
}

void aoConectarWiFi ()
{
  estadoLedVerde = HIGH;
  digitalWrite(pinLedVerde, estadoLedVerde);
}

void aoDesconectarWiFi ()
{
  estadoLedVermelho = HIGH;
  digitalWrite(pinLedVermelho, estadoLedVermelho);
}