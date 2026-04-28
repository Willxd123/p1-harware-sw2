#include <Arduino.h>

const int PIN_SALIDA = 5;   // Pin que enviará la señal
const int PIN_ENTRADA = 18; // Pin que escuchará la señal

void setup() {
  Serial.begin(115200);
  pinMode(PIN_SALIDA, OUTPUT);
  pinMode(PIN_ENTRADA, INPUT);
  
  Serial.println("\n╔═════════════════════════════════════╗");
  Serial.println("║  PRUEBA DIAGNÓSTICA DE PINES ESP32  ║");
  Serial.println("╚═════════════════════════════════════╝");
  Serial.println("Esperando 3 segundos para iniciar...");
  delay(3000);
}

void loop() {
  // 1. Enviamos un pulso de ENERGÍA (HIGH - 3.3V)
  digitalWrite(PIN_SALIDA, HIGH);
  delay(10); // Pausa microscópica para estabilizar
  int lecturaAlta = digitalRead(PIN_ENTRADA);
  
  // 2. Cortamos la energía (LOW - 0V)
  digitalWrite(PIN_SALIDA, LOW);
  delay(10);
  int lecturaBaja = digitalRead(PIN_ENTRADA);

  // 3. Imprimir el diagnóstico
  Serial.print("Prueba HIGH -> ");
  if (lecturaAlta == HIGH) {
    Serial.print("✅ ÉXITO");
  } else {
    Serial.print("❌ FALLO");
  }

  Serial.print("  |  Prueba LOW -> ");
  if (lecturaBaja == LOW) {
    Serial.println("✅ ÉXITO");
  } else {
    Serial.println("❌ FALLO");
  }

  delay(1000);
}