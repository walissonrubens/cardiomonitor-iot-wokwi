# CardioMonitor IoT (simulação no Wokwi)

Simulação educacional de um sistema de monitoramento remoto baseado em IoT, alinhada ao **ODS 3 (Saúde e Bem-Estar)**.
Um **ESP32** simulado no [Wokwi](https://wokwi.com) lê um **potenciômetro** (que faz o papel do sensor), converte a leitura em uma frequência cardíaca **simulada (bpm)**, aciona um **LED** e um **buzzer** em caso de alerta e se comunica pela internet com o protocolo **MQTT** (broker público `test.mosquitto.org`). Os dados são acompanhados e os comandos são enviados pelo **MQTTX Web**.

> **Aviso:** projeto didático. O potenciômetro **não** mede sinal cardíaco e o sistema **não** serve para diagnóstico ou monitoramento clínico.

Trabalho final da disciplina Objetos Inteligentes Conectados, Universidade Presbiteriana Mackenzie.
Autores: Walisson Rubens Lopes de Oliveira e André Luis de Oliveira.

- Vídeo-demonstração: **[COLE AQUI O LINK DO YOUTUBE]**
- Projeto no Wokwi: **[COLE AQUI O LINK DO PROJETO NO WOKWI (botão SHARE)]**

![Circuito no Wokwi](docs/circuito_wokwi.png)

## Como funciona
1. O ESP32 conecta ao Wi-Fi simulado (`Wokwi-GUEST`) e ao broker MQTT `test.mosquitto.org:1883`.
2. A cada 2 s lê o potenciômetro (GPIO34, 0 a 4095) e calcula `bpm = map(leitura, 0, 4095, 50, 150)`.
3. Se `bpm > 120` ou `bpm < 55`, há **alerta**: LED e buzzer são ligados.
4. Publica um JSON em `cardiomonitor/demo/data` e os estados do LED e do buzzer.
5. Assina `cardiomonitor/demo/command`: comandos recebidos alteram o LED e o buzzer (controle remoto bidirecional).

Fluxograma: [docs/fluxograma.png](docs/fluxograma.png)

## Hardware simulado
| Componente | Função | Ligação |
|---|---|---|
| ESP32 DevKit V1 | Microcontrolador com Wi-Fi e ADC | — |
| Potenciômetro | Entrada analógica (sensor simulado) | SIG → GPIO34, VCC → 3V3, GND → GND |
| LED vermelho + resistor 220 Ω | Atuador visual | GPIO18 → resistor → LED → GND |
| Buzzer | Atuador sonoro | GPIO19 → buzzer → GND |

Não há peças impressas em 3D nem caixa: é uma simulação. O circuito completo está em [`wokwi/diagram.json`](wokwi/diagram.json).

## Como reproduzir
1. Acesse <https://wokwi.com>, crie um projeto **ESP32** e substitua os arquivos pelos de [`wokwi/`](wokwi/): `sketch.ino`, `diagram.json` e `libraries.txt` (biblioteca **PubSubClient**).
2. Clique em **Start the simulation**. O monitor serial deve mostrar `Wi-Fi conectado!` e `Conectando MQTT... conectado!`.
3. Abra o **MQTTX Web** (<https://mqttx.app/web>) e crie uma conexão: host `test.mosquitto.org`, porta **8081**, caminho `/mqtt`, **SSL ligado** (WebSocket).
4. Assine `cardiomonitor/demo/data`. Mexa no potenciômetro e veja o JSON chegar.
5. Publique em `cardiomonitor/demo/command` (texto puro, **sem JSON**) um dos comandos abaixo.

![MQTTX Web](docs/mqttx_web.png)

## Protocolo MQTT
Comunicação TCP/IP, MQTT 3.1.1 (biblioteca PubSubClient), porta 1883, **sem TLS** e sem autenticação (broker público, apenas para fins didáticos; não envie dados pessoais).

| Tópico | Sentido | Conteúdo |
|---|---|---|
| `cardiomonitor/demo/data` | ESP32 → broker | `{"sensor":2355,"bpm":107,"alert":false}` a cada 2 s |
| `cardiomonitor/demo/led` | ESP32 → broker | `ON` ou `OFF` (estado do LED) |
| `cardiomonitor/demo/buzzer` | ESP32 → broker | `ON` ou `OFF` (estado do buzzer) |
| `cardiomonitor/demo/command` | broker → ESP32 | `LED_ON`, `LED_OFF`, `BUZZER_ON`, `BUZZER_OFF`, `ALERTA_ON`, `ALERTA_OFF` |

## Medição dos tempos de resposta
O `sketch.ino` mede os tempos dentro do ESP32, com `millis()`:
- **Sensor → MQTT:** o ESP32 assina o próprio tópico de dados e mede o tempo de ida e volta (RTT) até receber a mensagem de volta do broker; o tempo de ida é RTT/2.
- **Comando → atuador:** no monitor serial, digite `l` (LED) ou `b` (buzzer); o ESP32 publica o comando, mede o RTT até o callback acionar o pino e usa RTT/2.

Resultados (4 medições de cada, em ms; valores incluem a latência da rede simulada do Wokwi e do broker público):

| Caminho | Medidas | Média |
|---|---|---|
| Sensor → MQTT | 117,0 / 51,5 / 84,0 / 84,0 | 84,1 |
| Comando → LED | 85,5 / 85,5 / 85,5 / 86,0 | 85,6 |
| Comando → buzzer | 86,0 / 86,0 / 86,0 / 86,0 | 86,0 |

![Tempos de resposta](docs/tempos_resposta.png)

## Documentação do código (`wokwi/sketch.ino`)
- `setup()`: configura pinos, conecta ao Wi-Fi e define servidor e callback MQTT.
- `reconnect()`: reconecta ao broker (a cada 3 s) e assina `.../command` e `.../data`.
- `callback()`: converte o payload em texto; trata os comandos e aciona LED/buzzer; calcula as medições de tempo.
- `loop()`: mantém a conexão, trata as teclas `l`/`b`, lê o sensor a cada 2 s, publica o JSON e atualiza os atuadores.

## Limitações
Simulação: o potenciômetro não gera sinal fisiológico; o broker é público e sem criptografia; os tempos medidos incluem o ambiente simulado. Melhorias futuras: ESP32 real com sensor AD8232, MQTT com TLS e autenticação, painel no Node-RED.
