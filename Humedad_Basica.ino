  // Libreria sensor humedad
  #include <Wire.h>

  // Libreria sensor temperatura
  #include "DHT.h"

  // Librerias para conexion MQTT
  #include <WiFi.h>
  #include <PubSubClient.h>
  #include <WiFiClient.h>


  ////////////////////////////////////////////////////////////////////////////////////////
  // CONFIGURACION PARA CONECTARSE A MQTT
  ////////////////////////////////////////////////////////////////////////////////////////

  // Variables de RED WIFI
  const char* ssid = "Comunidad Innovadores";
  const char* password = "INn0V4-2K23!*";

  // Configuracion Cluster HiveMQ
  const char* mqtt_server = "161.132.4.108";
  const int mqtt_port = 1883;
  const char* mqtt_username = "sensores";
  const char* mqtt_password = "1234A5678a";

  // Canales a usar (TOPICOS)
  const char* humedad_topico = "sensor/humedad";
  const char* temperatura_topico = "sensor/temperatura";
  const char* humedadAire_topico = "sensor/humedadAire";

  // Conexión al broker
  WiFiClient espClient;
  PubSubClient client(espClient);

  unsigned long lastMsg = 0; 
  char msg[50];


  /////////////////////////////
  /// FUNCION CONECTAR A WIFI
  /////////////////////////////

  void setup_wifi() {
    delay(500);

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
    }
  }


  /////////////////////////////////////////////
  /// FUNCION RECIBIR MENSAJES MQTT
  /////////////////////////////////////////////
  void callback(char* topic, byte* payload, unsigned int length){
    Serial.print("Mensaje Recibido: ");
    Serial.println(topic);
  }



  ///////////////////////////////////////////
  /// RECONEXIÓN AUTOMÁTICA MQTT
  ///////////////////////////////////////////
  void reconnectMQTT() {
    while (!client.connected()) {
      if (client.connect("ESP32Client", mqtt_username, mqtt_password)) {
        client.subscribe("sensor/humedad"); 
      } else {
        delay(5000);
      }
    }
  }


  // Pines sensor YL-69
  const int pinAO = 35;
  const int pinDO = 34;

  // Pines LED y sensores
  int sensorValue;
  int sensorState;
  int humedad;

  #define ledRojo 13

  // Sensor temperatura/humedad DHT11
  const int pinDatos = 14;
  #define DHTTYPE DHT11
  DHT dht(pinDatos, DHTTYPE);



  ///////////////////////////////////////////////////
  /// ENVÍO OPTIMIZADO DE DATOS AL BROKER MQTT
  ///////////////////////////////////////////////////

  void enviarDatos(long sensorDato, const char* sensor, const char* topico){
    static int datoAnterior = -1;
    static unsigned long lastMsg = 0;
    const long intervalo = 5000;

    unsigned long ahora = millis();

    if (ahora - lastMsg > intervalo && abs(sensorDato - datoAnterior) >= 2) {
      lastMsg = ahora;
      datoAnterior = sensorDato;

      String payload = "{\""+ String(sensor) +"\":" + String(sensorDato) + "}";
      client.publish(topico, payload.c_str());

      Serial.print("MQTT -> ");
      Serial.println(payload);
    }
  }




  ///////////////////////////////////////////////////
  /// SETUP
  ///////////////////////////////////////////////////

  void setup() {
    Serial.begin(9600);

    pinMode(pinDO, INPUT);
    pinMode(ledRojo, OUTPUT);

    dht.begin();

    setup_wifi();

    client.setServer(mqtt_server, mqtt_port);
    client.setCallback(callback);
  }



  ///////////////////////////////////////////////////
  /// LOOP PRINCIPAL
  ///////////////////////////////////////////////////

  void loop() {

    if (!client.connected()) {
      reconnectMQTT();
    }
    client.loop();

    // Lecturas de sensores
    sensorValue = analogRead(pinAO);
    sensorState = digitalRead(pinDO);

    float temperatura = dht.readTemperature();
    float humedadAire = dht.readHumidity();

    humedad = map(sensorValue, 0, 4095, 100, 0);

    Serial.print("ADC: ");
    Serial.print(sensorValue);
    Serial.print(" | Humedad Suelo: ");
    Serial.print(humedad);
    Serial.print("% | Temp: ");
    Serial.print(temperatura);
    Serial.print("°C | Humedad Aire: ");
    Serial.print(humedadAire);
    Serial.println("%");

    // Estado crítico
    while (humedad <= 20) {

      enviarDatos(humedad, "humedad", humedad_topico);
      enviarDatos(temperatura, "temperatura", temperatura_topico);
      enviarDatos(humedadAire, "humedadAire", humedadAire_topico);

      digitalWrite(ledRojo, HIGH);
      delay(100);
      digitalWrite(ledRojo, LOW);
      delay(100);

      sensorValue = analogRead(pinAO);
      humedad = map(sensorValue, 0, 4095, 100, 0);
    }

    // Envío periódico
    enviarDatos(humedad, "humedad", humedad_topico);
    enviarDatos(temperatura, "temperatura", temperatura_topico);
    enviarDatos(humedadAire, "humedadAire", humedadAire_topico);

    delay(1000);
  }
