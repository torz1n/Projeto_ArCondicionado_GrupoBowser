## Como o sistema funciona

```
[Botões] ──► ESP32 ──(MQTT/TLS 8883)──► AWS IoT Core ──► (regras / backend)
                ▲                              │
                └──────── telemetria ◄─────────┘
```

1. O ESP32 conecta ao Wi-Fi (credenciais salvas ou portal de configuração).
2. Com a internet disponível, sincroniza o horário via NTP.
3. Abre uma conexão segura com o broker MQTT do **AWS IoT Core**, usando certificados X.509.
4. Ao apertar um botão, publica um comando JSON no tópico de comando.
5. O estado do ar condicionado chega pelo tópico de telemetria e é mostrado no LCD.

---

## Configuração de rede

### Portal de configuração do Wi-Fi

Se o ESP32 não conseguir conectar, ele abre um portal para cadastrar a rede.

| Parâmetro | Valor |
|---|---|
| Nome da rede (SSID) | `Portal_Bowser` |
| Senha | nenhuma |
| Falhas até abrir o portal automaticamente | 3 |
| Tempo que o portal fica aberto | 120 s |
| Abertura manual | segurar o botão BOOT (pino 0) por 3 s |

### Horário (NTP)

| Parâmetro | Valor |
|---|---|
| Fuso | `<-03>3` (Brasília) |
| Servidores | `pool.ntp.org` e `time.google.com` |
| Timestamp mínimo válido | `1767225600` (01/01/2026). Valores menores são tratados como "horário ainda não sincronizado" |

---

## Comunicação MQTT (AWS IoT Core)

| Parâmetro | Valor |
|---|---|
| Porta | 8883 (MQTT sobre TLS) |
| Client ID | `esp32-01bowser` |
| Tópico base | `senai134/bowser` |
| Identificação do ar (chave no DynamoDB) | `ar01` |
| Intervalo de envio | 5000 ms |

### Tópicos

| Tópico | Direção | Uso |
|---|---|---|
| `senai134/bowser/comando` | ESP32 → broker | Comandos dos botões (ligar/desligar, aumentar, diminuir) |
| `senai134/bowser/resposta` | ESP32 → broker | Confirmação de comando |
| `senai134/bowser/telemetria` | broker → ESP32 | Dados recebidos pelo dispositivo |
| `senai134/bowser/status` | ESP32 → broker | Status de conexão do dispositivo |

### Formato das mensagens

Comandos publicados em `/comando`:

```json
{ "alternar": true }   // botão Power
{ "aumentar": true }   // botão Temp +
{ "diminuir": true }   // botão Temp -
```

### Certificados

Os certificados ficam no sistema de arquivos do ESP32, na pasta `/certs`:

| Arquivo | Função |
|---|---|
| `AmazonRootCA1.pem` | Certificado raiz da Amazon (CA) |
| `certificate.pem.crt` | Certificado do dispositivo |
| `private.pem.key` | Chave privada do dispositivo |

> ⚠️ **Nunca suba `private.pem.key` ou `certificate.pem.crt` para o GitHub.** Adicione a pasta de certificados ao `.gitignore`. Se a chave já foi publicada, desative o certificado no IoT Core e gere outro.

---

## Controles físicos

| Botão | Pino | Ação | Mensagem enviada |
|---|---|---|---|
| Power | 15 | Liga/desliga o ar | `{"alternar": true}` |
| Temp + | 16 | Aumenta a temperatura | `{"aumentar": true}` |
| Temp − | 17 | Diminui a temperatura | `{"diminuir": true}` |
| BOOT | 0 | Segurar 3 s abre o portal Wi-Fi | — |

A leitura é feita pela biblioteca `Botao`, com os métodos `iniciar()`, `atualizar()` e `pressionou()`.

---

## Estrutura do código

| Função | O que faz |
|---|---|
| `setup()` | Inicia a serial, os botões e a conexão |
| `loop()` | Atualiza a conectividade e verifica os botões |
| `iniciarConexao()` | Configura portal, callbacks, tópico de status e inicia a conexão com a AWS |
| `aoConectarWiFi()` / `aoDesconectarWiFi()` | Atualizam `wifiConectado` e iniciam o NTP |
| `aoConectarMQTT()` / `aoDesconectarMQTT()` | Registram na serial o estado do broker |
| `aoReceberMensagemMQTT()` | Recebe as mensagens do broker e encaminha para o tratamento |
| `LigarEDesligar()` | Publica `{"alternar": true}` |
| `AumentarTemperatura()` | Publica `{"aumentar": true}` |
| `DiminuirTemperatura()` | Publica `{"diminuir": true}` |
| `tempoAgora_posix()` | Retorna o timestamp atual, ou 0 se o NTP ainda não sincronizou |

Se o broker cair, as mensagens ficam em fila e são enviadas quando a conexão voltar.

---

## Como usar

1. Instale as bibliotecas listadas acima na Arduino IDE ou no PlatformIO.
2. Crie a *Thing* no AWS IoT Core e baixe os três certificados.
3. Grave os certificados na pasta `/certs` do ESP32.
4. Ajuste `BROKER`, `CLIENT_ID` e `BASE_TOPICO` no código.
5. Grave o firmware e abra o Monitor Serial a 115200 baud.
6. Conecte-se à rede `Portal_Bowser` e cadastre o Wi-Fi.
7. Aperte os botões e acompanhe as mensagens no *MQTT test client* do IoT Core.

---

## Status do desenvolvimento

- [x] Conexão Wi-Fi com portal de configuração
- [x] Conexão segura com o AWS IoT Core
- [x] Sincronização de horário (NTP)
- [x] Leitura dos 3 botões e publicação dos comandos
- [x] Tratamento dos comandos recebidos
- [x] Leitura do DHT22 e envio da temperatura ambiente
- [x] Exibição das informações no LCD 20x4
- [x] Envio dos sinais IR para o ar-condicionado Fujitsu
- [x] Persistência do último estado com `Preferences`
- [x] Controle dos LEDs (pinos 5 e 6) e do LED RGB

---

## Autores

Projeto desenvolvido por Bruno Peregrino, Eduardo A. Parvo, Heitor Luque, Matheus Madeira e Thiago Carrascosa  — SENAI Paulo Antonio Skaf, São Caetano do Sul.
