#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// --- CONFIGURACIÓN WIFI Y MQTT ---
const char *ssid = "pc_will";
const char *password = "12345678ty";
const char *mqtt_server = "broker.hivemq.com";
const char *sensorIdUnico = "ESP32_ANILLO3_CALLE5";
String topicNivel = "/canales/" + String(sensorIdUnico) + "/nivel";

// --- PINES HARDWARE (VALIDADOS) ---
const int TRIG_PIN = 5;
const int ECHO_PIN = 18;

// --- CONFIGURACIÓN DE LA MAQUETA VIRTUAL ---
const float DISTANCIA_FONDO = 20.0;                               // Canal vacío (0%)
const float DISTANCIA_LLENO = 10.0;                               // Canal a punto de desbordar (100%)
const float PROFUNDIDAD_UTIL = DISTANCIA_FONDO - DISTANCIA_LLENO; // 10.0 cm de rango de medición

WiFiClient espClient;
PubSubClient client(espClient);

// Función para leer la distancia física
float leerDistancia()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duracion = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duracion == 0)
    return -1;
  return (duracion * 0.0343) / 2.0;
}

// Función para estabilizar la lectura (Mediana de 5 tomas rápidas)
float obtenerLecturaEstable()
{
  float muestras[5];
  int validas = 0;

  for (int i = 0; i < 5; i++)
  {
    float d = leerDistancia();
    if (d > 0)
    {
      muestras[validas] = d;
      validas++;
    }
    delay(20);
  }

  if (validas == 0)
    return -1;

  // Ordenar para sacar la mediana
  for (int i = 0; i < validas - 1; i++)
  {
    for (int j = 0; j < validas - i - 1; j++)
    {
      if (muestras[j] > muestras[j + 1])
      {
        float temp = muestras[j];
        muestras[j] = muestras[j + 1];
        muestras[j + 1] = temp;
      }
    }
  }
  return muestras[validas / 2];
}

void setup_wifi()
{
  Serial.print("\nConectando a WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi Conectado!");
}

void reconnect()
{
  while (!client.connected())
  {
    Serial.print("Conectando a MQTT...");
    if (client.connect(sensorIdUnico))
    {
      Serial.println(" ✅ OK");
    }
    else
    {
      Serial.print(" ❌ Fallo, rc=");
      Serial.print(client.state());
      Serial.println(" intentando en 2 segundos");
      delay(2000);
    }
  }
}

void setup()
{
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT_PULLDOWN); // Protección contra ruido

  Serial.println("\n╔═══════════════════════════════════════╗");
  Serial.println("║  SIAT-CD - MODO MAQUETA INICIADO      ║");
  Serial.println("╚═══════════════════════════════════════╝");

  setup_wifi();
  client.setServer(mqtt_server, 1883);
}

void loop()
{
  if (!client.connected())
  {
    reconnect();
  }
  client.loop();

  // 1. Obtener la distancia física real
  float distanciaReal = obtenerLecturaEstable();

  if (distanciaReal > 0)
  {
    // 2. Limitar la distancia a los bordes de la maqueta (entre 10 y 20 cm)
    if (distanciaReal > DISTANCIA_FONDO)
      distanciaReal = DISTANCIA_FONDO;
    if (distanciaReal < DISTANCIA_LLENO)
      distanciaReal = DISTANCIA_LLENO;

    // 3. Calcular el Nivel de Agua (Nivel sube cuando la distancia baja)
    float nivelCm = DISTANCIA_FONDO - distanciaReal;

    // 4. Calcular el Porcentaje (0 a 100%)
    float capacidadPct = (nivelCm / PROFUNDIDAD_UTIL) * 100.0;

    // 5. Monitoreo en Consola para la Defensa
    Serial.printf("📡 Distancia: %.1f cm | Nivel Agua: %.1f cm | Capacidad: %d%%\n",
                  distanciaReal, nivelCm, (int)capacidadPct);

    // 6. Armar el JSON EXACTO que espera NestJS
    StaticJsonDocument<128> doc;
    doc["nivel_cm"] = round(nivelCm * 100.0) / 100.0;
    doc["capacidad_pct"] = (int)capacidadPct;
    char payload[128];
    serializeJson(doc, payload);

    // 7. Enviar a HiveMQ
    client.publish(topicNivel.c_str(), payload);
  }

  // Enviar datos cada 1 segundo (ideal para ver la respuesta rápida en la maqueta)
  delay(1000);
}