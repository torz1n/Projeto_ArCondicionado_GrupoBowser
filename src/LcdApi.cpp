#include <Arduino.h>
#include "LcdApi.h"
#include <WiFiClientSecure.h>
#include "secrets.h"

//! =================== LCD =====================
LiquidCrystal_I2C lcd = LiquidCrystal_I2C(0x27, 20, 4);

//! =================== API =====================
const String enderecoAPI = "https://wttr.in/Sao+Caetano+do+Sul?m&lang=pt&format=";

int temperaturaExterna = 0;
bool temperaturaExternaValida = false;

float temperaturaSala = 0;
int ultimaTemperaturaSalva = 23;

void mostrarTemperaturaExterna()
{
    limparLinha(3);
    lcd.setCursor(0, 3);

    if (temperaturaExternaValida)
    {
        lcd.print("Externa: ");
        lcd.print(temperaturaExterna);
        lcd.print((char)223); //? simbolo de grau
        lcd.print("C");
    }
    else
    {
        lcd.print("Externa: --"); //? ainda nao conseguiu ler
    }
}

void limparLinha(int linha) //? Função simples que limpa a linha do LCD.
{
  lcd.setCursor(0, linha);
  lcd.print("                    ");
}

void atualizarLinhaTemperaturas()
{
  limparLinha(2);      
  lcd.setCursor(0, 2); 
  lcd.print("Ar:");
  lcd.print(ultimaTemperaturaSalva); 
  lcd.print("C Sala:");
  lcd.print(temperaturaSala, 1); 
  lcd.print("C");
}

//! ================== API =====================

bool atualizarClimaExterno() //? função booleana que verifica se a mensagem foi montada corretamente ou não
{
  String resposta = requestClimaAPI("%t");
  if (resposta.isEmpty())
    return false; 

  temperaturaExterna = resposta.toInt();
  temperaturaExternaValida = true;
  return true;
}

String requestClimaAPI(String codigo)
{
  WiFiClientSecure clienteWifi;
  HTTPClient http;
  
  clienteWifi.setCACert(certAPI);
  http.begin(clienteWifi, (enderecoAPI + codigo));
  http.setTimeout(5000);

  int codigoHTTP = http.GET(); //*com http.GET(), vem o codigo HTTP da pagina
  String respostaPadrao;

  if (codigoHTTP == 200) //* se retornar tudo certo
  {
    respostaPadrao = http.getString(); //*aqui eu pego o texto da pagina completo
  }
  else //* deu algum tipo de erro
  {
    Serial.printf("Algum erro ocorreu: %d", codigoHTTP);
  }

  http.end();
  return respostaPadrao;
}