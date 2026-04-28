#include <Arduino.h>

const int TRIG_PIN = 5;
const int ECHO_PIN = 18;

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  // LA MAGIA ESTÁ AQUÍ: INPUT_PULLDOWN mata el ruido eléctrico
  pinMode(ECHO_PIN, INPUT_PULLDOWN); 
  Serial.println("\n--- PRUEBA ANTI-RUIDO (PULL-DOWN ACTIVADO) ---");
}

void loop() {
  // Asegurarnos de que el trigger esté apagado
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5); // Le damos un respiro al pin
  
  // Disparo
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duracion = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duracion == 0) {
    Serial.println("⚠️ ERROR: Timeout (Obstáculo muy lejos o sin eco)");
  } else {
    float distancia = (duracion * 0.0343) / 2.0;
    Serial.print("Distancia real: ");
    Serial.print(distancia);
    Serial.println(" cm");
  }

  delay(500);
}