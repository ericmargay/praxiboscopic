// Praxiboscopic · prueba de los motores con una LILYGO T7-S3 (ESP32-S3).
//
// Solo mueve los motores: primero uno, después el otro y al final los dos a la vez. No es el programa de la obra.
//
// Placa en el IDE de Arduino: «ESP32S3 Dev Module», con «USB CDC On Boot: Enabled» para ver el monitor serie por el
// cable USB-C. Monitor serie a 115200 baudios, con fin de línea «Nueva línea». No usa bibliotecas.
//
// Conexión, toda en la hilera del pin 7 de la T7-S3 (de la antena al USB-C: TXD, RXD, 14, 13, 3-1, 12-1, GND, 5V, TDO, 7).
// Cada señal pasa por un transistor 2N4401, porque la carátula del DM542 pide de 5 a 24 V y la placa da 3,3 V:
//   14   → 1 kΩ → base de Q1; colector de Q1 → PUL− del driver 1
//   13   → 1 kΩ → base de Q2; colector de Q2 → DIR− del driver 1
//   12-1 → 1 kΩ → base de Q3; colector de Q3 → PUL− del driver 2
//   7    → 1 kΩ → base de Q4; colector de Q4 → DIR− del driver 2
//   GND  → riel azul de la protoboard: los cuatro emisores
//   5V   → riel rojo de la protoboard: PUL+ y DIR+ de los dos drivers
// ENA+ y ENA− se quedan sin cable: así el driver está habilitado.
// El 2N4401, con la cara plana al frente y las patas hacia abajo: emisor, base y colector.
// Agujero por agujero, en el visor de conexiones: electronica.html?prueba=motores
//
// Con el pin en alto el transistor conduce y enciende la entrada del driver: la misma polaridad que tendría el pin
// conectado directo a PUL+ con PUL− a tierra, así que el programa no cambia de una conexión a la otra.
//
// Sin monitor serie: cada pulsación del botón Boot corre la prueba siguiente (motor 1, motor 2, los dos).

const int PIN_PUL1 = 14;  // pasos del motor 1
const int PIN_DIR1 = 13;  // sentido del motor 1
const int PIN_PUL2 = 12;  // pasos del motor 2
const int PIN_DIR2 = 7;   // sentido del motor 2
const int PIN_BOOT = 0;   // botón Boot de la placa: en bajo cuando se pulsa

const long PULSOS_POR_VUELTA = 3200;  // DM542 en 1/16 de paso: SW5 ON, SW6 ON, SW7 OFF, SW8 ON

// una tanda de pulsos con rampa, en uno de los motores o en los dos a la vez
void pulsos(bool uno, bool dos, long cuantos, float rpm) {
  float hz = rpm / 60.0f * PULSOS_POR_VUELTA;
  float hz0 = hz < 800.0f ? hz : 800.0f;
  long rampa = cuantos / 2 < 800 ? cuantos / 2 : 800;
  for (long k = 0; k < cuantos; k++) {
    long r = k < cuantos - 1 - k ? k : cuantos - 1 - k;
    float f = (r >= rampa || rampa == 0) ? hz : hz0 + (hz - hz0) * r / rampa;
    unsigned long periodo = (unsigned long)(1000000.0f / f);
    if (uno) digitalWrite(PIN_PUL1, HIGH);
    if (dos) digitalWrite(PIN_PUL2, HIGH);
    delayMicroseconds(20);
    if (uno) digitalWrite(PIN_PUL1, LOW);
    if (dos) digitalWrite(PIN_PUL2, LOW);
    delayMicroseconds(periodo > 40 ? periodo - 20 : 20);
  }
}

void sentido(bool uno, bool dos, bool ida) {
  if (uno) digitalWrite(PIN_DIR1, ida ? HIGH : LOW);
  if (dos) digitalWrite(PIN_DIR2, ida ? HIGH : LOW);
  delayMicroseconds(200);
}

const char *cual(bool uno, bool dos) {
  return uno && dos ? "Los dos motores" : uno ? "Motor 1" : "Motor 2";
}

long acotar(long rpm) {
  if (rpm <= 0) rpm = 30;
  if (rpm < 5) rpm = 5;
  if (rpm > 300) rpm = 300;
  return rpm;
}

// una vuelta y de regreso
void vuelta(bool uno, bool dos, long rpm) {
  rpm = acotar(rpm);
  Serial.printf("  %s: una vuelta a %ld rpm...\n", cual(uno, dos), rpm);
  sentido(uno, dos, true);
  pulsos(uno, dos, PULSOS_POR_VUELTA, rpm);
  delay(500);
  Serial.println("  ...y de regreso.");
  sentido(uno, dos, false);
  pulsos(uno, dos, PULSOS_POR_VUELTA, rpm);
  Serial.println("  Listo. El eje debe quedar donde empezo.");
}

// diez idas y vueltas seguidas: si la marca del eje termina donde empezo, no se pierden pasos
void repetir(bool uno, bool dos, long rpm) {
  rpm = acotar(rpm);
  Serial.printf("  %s: 10 idas y vueltas a %ld rpm. Cualquier tecla para parar.\n", cual(uno, dos), rpm);
  for (int k = 1; k <= 10 && !Serial.available(); k++) {
    sentido(uno, dos, true);
    pulsos(uno, dos, PULSOS_POR_VUELTA, rpm);
    delay(200);
    sentido(uno, dos, false);
    pulsos(uno, dos, PULSOS_POR_VUELTA, rpm);
    delay(200);
    Serial.printf("  %d de 10\n", k);
  }
  Serial.println("  Listo. La marca del eje debe estar donde empezo.");
}

String linea(unsigned long esperaMs) {
  unsigned long fin = millis() + esperaMs;
  while (millis() < fin) {
    if (Serial.available()) {
      String s = Serial.readStringUntil('\n');
      s.trim();
      if (s.length()) return s;
    }
    if (digitalRead(PIN_BOOT) == LOW) return "boot";
    delay(10);
  }
  return "";
}

void ayuda() {
  Serial.println();
  Serial.println("Praxiboscopic · prueba de motores con la T7-S3");
  Serial.println("  ?        esta lista");
  Serial.println("  1 [rpm]  motor 1: una vuelta y de regreso (30 rpm si no dices cuantas; hasta 300)");
  Serial.println("  2 [rpm]  motor 2: lo mismo");
  Serial.println("  3 [rpm]  los dos a la vez");
  Serial.println("  a [rpm]  motor 1: 10 idas y vueltas seguidas");
  Serial.println("  b [rpm]  motor 2: 10 idas y vueltas seguidas");
  Serial.println("  c [rpm]  los dos: 10 idas y vueltas seguidas");
  Serial.println("  Boton Boot: corre la prueba siguiente (1, 2, 3) sin monitor serie.");
  Serial.println();
}

void setup() {
  for (int p : { PIN_PUL1, PIN_DIR1, PIN_PUL2, PIN_DIR2 }) {
    pinMode(p, OUTPUT);
    digitalWrite(p, LOW);
  }
  pinMode(PIN_BOOT, INPUT_PULLUP);
  Serial.begin(115200);
  Serial.setTimeout(50);
  delay(300);
  ayuda();
}

int siguiente = 1;  // la prueba que toca con el boton Boot

void loop() {
  String s = linea(1000);
  if (!s.length()) return;
  if (s == "boot") {
    while (digitalRead(PIN_BOOT) == LOW) delay(10);  // se espera a que lo suelten
    delay(300);
    vuelta(siguiente != 2, siguiente != 1, 30);
    siguiente = siguiente % 3 + 1;
    return;
  }
  char c = s[0];
  long n = s.length() > 1 ? s.substring(1).toInt() : 0;
  Serial.printf("> %s\n", s.c_str());
  switch (c) {
    case '?': ayuda(); break;
    case '1': vuelta(true, false, n); break;
    case '2': vuelta(false, true, n); break;
    case '3': vuelta(true, true, n); break;
    case 'a': repetir(true, false, n); break;
    case 'b': repetir(false, true, n); break;
    case 'c': repetir(true, true, n); break;
    default: Serial.println("  No conozco ese comando. Escribe ? para ver la lista."); break;
  }
  while (Serial.available()) Serial.read();  // lo que se haya tecleado durante la prueba
}
