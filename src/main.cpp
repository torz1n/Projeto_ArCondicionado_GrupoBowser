#include <Arduino.h>
#include <ArduinoJson.h>
#include <LiquidCrystal_I2C.h>
#include <DHTesp.h>
#include <ConectividadeESP32.h>
#include <IRremoteESP8266.h>
#include <ir_Fujitsu.h>
#include <IRsend.h>
#include <Botao.h>
#include <Preferences.h>
#include <HTTPClient.h>

void iniciarConexao();
void aoConectarWiFi();
void aoDesconectarWiFi();
void aoConectarMQTT();
void aoDesconectarMQTT();
void aoReceberMensagemMQTT(const char *topico, const String &mensagem);
bool LigarEDesligar();
bool AumentarTemperatura();
bool DiminuirTemperatura();
bool AjustarTemperatura(int passo);
bool DefinirPower(bool novoEstado);
void tratarJsonComando(const String &mensagem);
String requestClimaAPI(String codigo);
bool atualizarClimaExterno();
void mostrarTemperaturaExterna();
void limparLinha(int linha);
void atualizarLinhaTemperaturas();

//! ======================================================= PORTAL =======================================================
#define NOME_PORTAL "Portal_Bowser"                                   //? Nome da rede para configurar o WiFi
#define SENHA_PORTAL nullptr                                          //? Ponteiro vazio -> Sem senha
ConfigWiFi minhaRede = ConfigWiFi{"SENAI EDUCACIONAL", {"info@134"}}; //? configuração do wifi pra uso do beginAWS
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3;                            //? Quantidade de tentativas de conexao para abrir o portal automaticamente
const uint32_t TEMPO_PORTAL_SEG = 120;                                //? Quantidade de tempo que o portal fica aberto

//! ===================================================== BROKER MQTT =====================================================
#define BROKER "a2iryx2sibomfx-ats.iot.us-east-1.amazonaws.com" // DOMAIN
#define PORTA_BROKER 8883
#define CLIENT_ID "esp32-bowser"
#define BASE_TOPICO "senai134/bowser"
#define CERT_CA "/certs/AmazonRootCA1.pem"
#define CERT_DISPOSITIVO "/certs/certificate.pem.crt"
#define CERT_CHAVE "/certs/private.pem.key"
const uint32_t INTERVALO_ENVIO_MS = 5000LU;

//! ===================================================== ID DESTE AR ======================================================
//? Identificacao deste ar (chave do DynamoDB). Nao e usado para filtrar comandos recebidos.
//? Util quando este ESP32 publicar telemetria/resposta com o proprio id.
#define ID_AR "esp_ar_condicionado"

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

//! CONFIRMAR: em ESP32 classico os GPIO 6 a 11 sao da flash e nao podem ser usados.
const int pinLedVermelho = 5;
const int pinLedVerde = 6;

//! ====================================================== ESTADO GLOBAL ==================================================
bool estadoLedVerde = LOW;
bool estadoLedVermelho = LOW;
bool wifiConectado = false; //? true enquanto o WiFi esta conectado (atualizado pelos callbacks)

bool estadoPower = false;        //? true = ar ligado, false = ar desligado
int ultimaTemperaturaSalva = 23; //? so o valor padrao; o valor real e lido da flash no setup()

int temperaturaExterna = 0;            //? PARA O LCD
bool temperaturaExternaValida = false; //? PARA O LCD

float temperaturaSala = 0; //? grava a temp atual da sala com o sensor

//! ====================================================== CONFIG OBJETO(S) AR ====================================================
IRFujitsuAC ar(pinLedInfra);

//! ====================================================== CONFIG OBJETOS BOTÃO ===================================================
Botao botaoPower(pinoBotaoPower);
Botao botaoAumentar(pinoBotaoTempUp);
Botao botaoDiminuir(pinoBotaoTempDown);

//! ======================================================= CONFIG OBJETO PREFERENCES =============================================
Preferences preferences;

//! ======================================================= CONFIG OBJETO LCD ===================================================
LiquidCrystal_I2C lcd(0x27, 20, 4);

//! ======================================================= CONFIG OBJETO DHT22 =================================================
DHTesp dhtSensor;

const String enderecoAPI = "https://wttr.in/Sao+Caetano+do+Sul?m&lang=pt&format=";

void setup()
{
  Serial.begin(115200); //? primeiro de tudo, para ver as mensagens dos proximos passos

  //? Abre a memoria ANTES de ler qualquer valor dela
  preferences.begin("ar", false);
  estadoPower = preferences.getBool("power", false);
  ultimaTemperaturaSalva = preferences.getInt("ultimaTemperatura", 23);
  ultimaTemperaturaSalva = constrain(ultimaTemperaturaSalva, kFujitsuAcMinTemp, kFujitsuAcMaxTemp);
  Serial.printf("Estado salvo: %s | Temperatura salva: %d\n", estadoPower ? "ligado" : "desligado", ultimaTemperaturaSalva);

  //? Hardware basico pronto ANTES da conexao (os callbacks do WiFi usam LED e LCD)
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

void atualizarLinhaTemperaturas()
{
  limparLinha(2);      // apaga o que estava escrito na linha 2
  lcd.setCursor(0, 2); // vai para o começo da linha 2
  lcd.print("Ar:");
  lcd.print(ultimaTemperaturaSalva); // temperatura do ar, ex: 23
  lcd.print("C Sala:");
  lcd.print(temperaturaSala, 1); // temperatura do sensor, com 1 casa decimal, ex: 25.3
  lcd.print("C");
}

void limparLinha(int linha) //? Função simples que limpa a linha do LCD.
{
  lcd.setCursor(0, linha);
  lcd.print("                    ");
}

bool atualizarClimaExterno() //? função booleana que verifica se a mensagem foi montada corretamente ou não
{
  String resposta = requestClimaAPI("%t");
  if (resposta.isEmpty())
    return false; //? falhou: mantem o ultimo valor e NAO inventa 0

  temperaturaExterna = resposta.toInt();
  temperaturaExternaValida = true;
  return true;
}

void mostrarTemperaturaExterna()
{
  limparLinha(3);
  lcd.setCursor(0, 3);

  if (temperaturaExternaValida)
  {
    lcd.print("Externa: ");
    lcd.print(temperaturaExterna);
    lcd.print((char)223); //? simbolo de grau na maioria dos LCDs HD44780
    lcd.print("C");
  }
  else
  {
    lcd.print("Externa: --"); //? ainda nao conseguiu ler
  }
}

bool LigarEDesligar()
{
  return DefinirPower(!estadoPower); //? alternar = pedir o estado oposto ao atual
}

//? Funcao unica que liga/desliga de verdade. Botao local, "alternar" e "ligado" do JSON passam por aqui
//? Retorna true se enviou o IR, false se nao havia nada a fazer
bool DefinirPower(bool novoEstado)
{
  if (novoEstado == estadoPower)
  {
    Serial.printf("Ar ja esta %s: nada a enviar\n", estadoPower ? "ligado" : "desligado");
    return false;
  }

  estadoPower = novoEstado; //? 1º: atualiza. A partir daqui, estadoPower é o estado NOVO

  ar.setTemp(ultimaTemperaturaSalva); //? 2º: temperatura ANTES do on/off (setTemp mexe no comando interno)
  estadoPower ? ar.on() : ar.off();   //? 3º: comando do estado novo
  ar.send();                          //? 4º: envia o IR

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

  //? Apos conectar o WiFi, sincroniza o horario via NTP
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

time_t tempoAgora_posix() // pega o tempo atual do posix (timestamp)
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
  JsonDocument doc; //? ArduinoJson v7. Na v6 troque por StaticJsonDocument<256> doc;
  DeserializationError erro = deserializeJson(doc, mensagem);

  if (erro)
  {
    Serial.printf("Erro ao interpretar o JSON: %s\n\r", erro.c_str());
    return; //? nada foi executado, entao nao ha o que confirmar/registrar
  }

  //? id_arCondicionado do comando e so identificacao: NAO filtra, so registra no Serial
  const char *id = doc["id_arCondicionado"] | "";
  Serial.printf("Comando recebido (id_arCondicionado: '%s')\n\r", id);

  int executados = 0; //? quantos comandos realmente geraram IR

  //? Power. Campo ausente = nenhuma acao. "ligado" tem prioridade sobre "alternar"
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

  //? Temperatura (ignora se o ar estiver desligado ou no limite)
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

  //? So confirma/registra quando algo realmente aconteceu no ar
  if (executados == 0)
  {
    Serial.println("Nenhum comando executado: sem confirmacao");
    return;
  }

  //? JSON de confirmacao = o item que vai para o DynamoDB.
  //? O ts NAO vai aqui: a regra do IoT Core adiciona com timestamp() (hora da AWS, em ms),
  //? entao o ESP2 nao depende do NTP para registrar.
  JsonDocument resp;
  resp["id_arCondicionado"] = ID_AR;
  resp["temperatura"] = ultimaTemperaturaSalva; //? numero
  resp["ligado"] = estadoPower;

  String saida;
  serializeJson(resp, saida);
  Serial.printf("Resposta (handshake): %s\n\r", saida.c_str());
  conectividade.publicar(TOPICO_PUB[1], saida);
}

String requestClimaAPI(String codigo)
{
  HTTPClient http;
  http.begin(enderecoAPI + codigo);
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