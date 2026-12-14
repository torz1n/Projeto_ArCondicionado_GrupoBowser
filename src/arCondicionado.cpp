#include <Arduino.h>
#include "Preferences.h"
#include "arCondicionado.h"
#include "LcdApi.h"

//! ================ PREFS ===============
Preferences preferences;

//! ================ AR ==================

IRFujitsuAC ar(pinLedInfra);

bool estadoPower = false;

bool LigarEDesligar()
{
  return DefinirPower(!estadoPower); //? alternar = pedir o estado oposto ao atual
}

bool DefinirPower(bool novoEstado)
{
  if (novoEstado == estadoPower)
  {
    Serial.printf("Ar ja esta %s: nada a enviar\n", estadoPower ? "ligado" : "desligado");
    return false;
  }

  estadoPower = novoEstado; 

  ar.setTemp(ultimaTemperaturaSalva); 
  estadoPower ? ar.on() : ar.off();   
  ar.send();                          

  preferences.putBool("power", estadoPower); //? 5º: salva uma vez so, o estado novo
  Serial.println(estadoPower ? "Enviado: LIGAR" : "Enviado: DESLIGAR");
  return true;
}

bool AumentarTemperatura()
{
  return AjustarTemperatura(+1);
}

bool DiminuirTemperatura()
{
  return AjustarTemperatura(-1);
}

//? Retorna true se enviou o IR, false se ignorou (ar desligado ou limite)
bool AjustarTemperatura(int passo)
{
  if (!estadoPower)
  {
    Serial.println("Ar desligado: temperatura nao alterada");
    return false;
  }

  int novaTemperatura = ultimaTemperaturaSalva + passo;

  if (novaTemperatura < kFujitsuAcMinTemp || novaTemperatura > kFujitsuAcMaxTemp)
  {
    Serial.printf("Limite atingido (%d a %d)\n", kFujitsuAcMinTemp, kFujitsuAcMaxTemp);
    return false;
  }

  ar.setTemp(novaTemperatura);
  ar.send();

  ultimaTemperaturaSalva = novaTemperatura;
  atualizarLinhaTemperaturas();
  preferences.putInt("ultimaTemperatura", novaTemperatura);
  Serial.printf("Temperatura enviada: %d\n", novaTemperatura);
  return true;
}