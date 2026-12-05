// CardioMonitor IoT - versão com medição de tempos de resposta (Wokwi / ESP32)
// Igual ao sketch original, com 3 acréscimos marcados com [MEDIÇÃO]:
//  1) Sensor -> MQTT: o ESP32 assina o próprio tópico de dados e mede o tempo
//     entre publicar e receber de volta do broker (RTT). Tempo de ida ≈ RTT/2.
//  2) Comando -> atuador: no Monitor Serial, digite  l  (LED) ou  b  (buzzer).
//     O ESP32 publica o comando no tópico de comando e mede o tempo até o
//     callback acionar o pino (RTT). Tempo da ação do atuador ≈ RTT/2.
//  3) Correção: removido o "return" do setup() (impedia configurar o MQTT se o Wi-Fi falhasse).
#include <WiFi.h>
#include <PubSubClient.h>

const char* mqtt_server = "test.mosquitto.org";
const int   mqtt_port   = 1883;
const char* topic_data    = "cardiomonitor/demo/data";
const char* topic_led     = "cardiomonitor/demo/led";
const char* topic_buzzer  = "cardiomonitor/demo/buzzer";
const char* topic_command = "cardiomonitor/demo/command";

#define SENSOR_PIN 34
#define LED_PIN 18
#define BUZZER_PIN 19

WiFiClient espClient;
PubSubClient client(espClient);
bool ledState = false, buzzerState = false;
unsigned long lastSend = 0;

unsigned long tData = 0;   // [MEDIÇÃO] instante da última publicação de dados
unsigned long tCmd = 0;    // [MEDIÇÃO] instante do último comando de teste
const char* cmdTeste = ""; // [MEDIÇÃO] qual atuador está sendo medido
int nSensor = 0, nLed = 0, nBuz = 0;

void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];

  if (String(topic) == topic_data) {                 // [MEDIÇÃO] eco dos próprios dados
    if (tData != 0) {
      unsigned long rtt = millis() - tData; tData = 0; nSensor++;
      Serial.printf("MEDIDA SENSOR #%d: RTT=%lu ms | tempo sensor->MQTT ~ %.1f ms\n", nSensor, rtt, rtt / 2.0);
    }
    return;
  }

  Serial.print("Comando MQTT recebido: "); Serial.println(msg);
  if (msg == "ALERTA_ON")  { ledState = true;  buzzerState = true; }
  if (msg == "ALERTA_OFF") { ledState = false; buzzerState = false; }
  if (msg == "LED_ON") ledState = true;
  if (msg == "LED_OFF") ledState = false;
  if (msg == "BUZZER_ON") buzzerState = true;
  if (msg == "BUZZER_OFF") buzzerState = false;
  digitalWrite(LED_PIN, ledState);
  digitalWrite(BUZZER_PIN, buzzerState);

  if (tCmd != 0) {                                   // [MEDIÇÃO] atuador acionado
    unsigned long rtt = millis() - tCmd; tCmd = 0;
    int n = (String(cmdTeste) == "LED") ? ++nLed : ++nBuz;
    Serial.printf("MEDIDA ATUADOR %s #%d: RTT=%lu ms | tempo comando->atuador ~ %.1f ms\n", cmdTeste, n, rtt, rtt / 2.0);
  }
  client.publish(topic_led, ledState ? "ON" : "OFF");
  client.publish(topic_buzzer, buzzerState ? "ON" : "OFF");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Conectando MQTT...");
    String clientId = "CardioMonitor-" + String(random(1000, 9999));
    if (client.connect(clientId.c_str())) {
      Serial.println(" conectado!");
      client.subscribe(topic_command);
      client.subscribe(topic_data);                  // [MEDIÇÃO]
    } else {
      Serial.print("Falhou. Código: "); Serial.println(client.state());
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT); pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW); digitalWrite(BUZZER_PIN, LOW);
  Serial.println("CardioMonitor IoT iniciando...");
  WiFi.mode(WIFI_STA);
  WiFi.begin("Wokwi-GUEST", "");
  int tentativas = 0;
  while (WiFi.status() != WL_CONNECTED && tentativas < 30) { delay(500); Serial.print("."); tentativas++; }
  if (WiFi.status() == WL_CONNECTED) { Serial.println("\nWi-Fi conectado!"); Serial.println(WiFi.localIP()); }
  else Serial.println("\nFalha ao conectar no Wi-Fi!");
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  if (Serial.available()) {                          // [MEDIÇÃO] teste de atuador
    char c = Serial.read();
    if (c == 'l' || c == '1') { cmdTeste = "LED";    tCmd = millis(); client.publish(topic_command, ledState ? "LED_OFF" : "LED_ON"); }
    if (c == 'b') { cmdTeste = "BUZZER"; tCmd = millis(); client.publish(topic_command, buzzerState ? "BUZZER_OFF" : "BUZZER_ON"); }
  }

  if (millis() - lastSend >= 2000) {
    lastSend = millis();
    int sensorValue = analogRead(SENSOR_PIN);
    int bpm = map(sensorValue, 0, 4095, 50, 150);
    bool alert = (bpm > 120 || bpm < 55);
    String payload = "{\"sensor\":" + String(sensorValue) + ",\"bpm\":" + String(bpm) + ",\"alert\":" + String(alert ? "true" : "false") + "}";
    tData = millis();                                // [MEDIÇÃO]
    client.publish(topic_data, payload.c_str());
    Serial.println("--------------------");
    Serial.print("Sensor: "); Serial.println(sensorValue);
    Serial.print("BPM simulado: "); Serial.println(bpm);
    Serial.print("Alerta: "); Serial.println(alert ? "SIM" : "NAO");
    Serial.print("MQTT enviado: "); Serial.println(payload);
    ledState = alert; buzzerState = alert;
    digitalWrite(LED_PIN, ledState); digitalWrite(BUZZER_PIN, buzzerState);
    client.publish(topic_led, ledState ? "ON" : "OFF");
    client.publish(topic_buzzer, buzzerState ? "ON" : "OFF");
  }
}
