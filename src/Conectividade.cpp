#include "Conectividade.h"

bool estadoLedVerde = LOW;
bool estadoLedVermelho = LOW;
bool wifiConectado = false; 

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
  estadoLedVerde = LOW;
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