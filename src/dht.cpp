#include "dht.h"

DHTesp dhtSensor;

unsigned long tempoInicialLeituraSensor = 0;
const unsigned long tempoEntreLeituraSensor = 2000;

void leituraSensor()
{
    //? Leitura do DHT22 a cada 2s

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
}