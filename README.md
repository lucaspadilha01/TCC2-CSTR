# TCC: automação e controle de um reator CSTR com ESP32

Sistema que mede e controla o nível, a temperatura e a agitação de um reator de tanque agitado contínuo (CSTR) em escala de bancada, e envia as leituras para a nuvem. Trabalho de conclusão de curso, versão de maio de 2022.

## Como funciona

```mermaid
flowchart LR
    T[5 sensores de temperatura<br/>DS18B20] --> E[ESP32 principal]
    B[Célula de carga<br/>HX711] --> E
    E -->|PWM| P[Bombas de água<br/>fria e quente]
    E -->|PWM| A[Aquecimento]
    E -->|ESP-NOW| M[ESP32 secundário<br/>motor de passo]
    E -->|MQTT| N[IBM Cloud IoT]
```

| Variável | Medição | Atuação | Valor desejado |
|---|---|---|---|
| Nível | Célula de carga com HX711 | PWM nas duas bombas, com um PID para cada | 1 litro |
| Temperatura | 3 sensores no reator e 1 em cada tanque | PWM no aquecimento, com PID | 32 °C |
| Agitação | Não medida | Velocidade enviada por ESP-NOW a outro ESP32 | 100 rpm |

A cada 3 segundos, o ESP32 publica 10 leituras por MQTT: cinco temperaturas, o volume, três sinais de PWM e a velocidade de agitação.

## Como usar

1. Instale na Arduino IDE o suporte a ESP32 (versão 1.0.6) e as bibliotecas HX711, OneWire, DallasTemperature, PID_v2 e PubSubClient.
2. Copie `cstr_esp32/config.example.h` para `cstr_esp32/config.h` e preencha o Wi-Fi, a conta de IoT e o endereço MAC do segundo ESP32.
3. Abra `cstr_esp32/cstr_esp32.ino` e grave na placa.

Os pinos, o fator de calibração da balança e os ganhos dos PIDs são os da bancada original.

## Limitações

- O código do ESP32 que aciona o motor de passo não está neste repositório.
- Nesta versão, a leitura dos sensores ainda não alimenta a entrada do PID de temperatura.
- As credenciais foram movidas para `config.h` ao publicar. O código não foi testado de novo na bancada depois disso.
