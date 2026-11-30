// Praxiboscopic · prueba de los motores con un Arduino de 5 V (Uno, Nano o Mega), sin transistores.
//
// Solo mueve los motores: primero uno, después el otro y al final los dos a la vez. No es el programa de la obra.
// Los pines de estos Arduinos dan 5 V, que es lo que pide la carátula del DM542 (de 5 a 24 V): van directo al driver.
// Con un Arduino de 3,3 V (Due, Zero, MKR, Nano 33) no sirve así.
//
// Conexión:
//   2   → PUL+ del driver 1        4 → PUL+ del driver 2
//   3   → DIR+ del driver 1        5 → DIR+ del driver 2
//   GND → PUL− y DIR− de los dos drivers
// ENA+ y ENA− se quedan sin cable: así el driver está habilitado. El pin 5V del Arduino no se usa.
// El 13 no va al driver a propósito: el Arduino lo hace parpadear al arrancar y el driver lo leería como pasos.
// Aquí solo enciende el LED «L» de la placa mientras salen pulsos.
//
// Al arrancar, sin tocar nada: a los 2 s los dos motores dan una vuelta y regresan. El botón RESET lo repite.
// Así la prueba no depende del monitor serie: LED «L» encendido y motor quieto quiere decir que la falla
// está del Arduino hacia el motor, no en el programa.
//
// Monitor serie a 115200 baudios, con fin de línea «Nueva línea». No usa bibliotecas.

const int PIN_PUL1 = 2;  // pasos del motor 1
const int PIN_DIR1 = 3;  // sentido del motor 1
const int PIN_PUL2 = 4;  // pasos del motor 2
const int PIN_DIR2 = 5;  // sentido del motor 2

const int SALIDAS[] = { PIN_PUL1, PIN_DIR1, PIN_PUL2, PIN_DIR2 };

const long PULSOS_POR_VUELTA = 3200;  // DM542 en 1/16 de paso: SW5 ON, SW6 ON, SW7 OFF, SW8 ON

// Una tanda de pulsos con rampa, en uno de los motores o en los dos a la vez. Todo con enteros y contra el reloj
// (micros): en un Arduino de 8 bits las cuentas tardan, y así el tiempo que toman no alarga la vuelta.
void pulsos(bool uno, bool dos, long cuantos, long rpm) {
  unsigned long hz = (unsigned long)rpm * PULSOS_POR_VUELTA / 60;
  unsigned long hz0 = hz < 800 ? hz : 800;
  long rampa = cuantos / 2 < 800 ? cuantos / 2 : 800;
  unsigned long periodo = 1000000UL / hz0;
  digitalWrite(LED_BUILTIN, HIGH);
  unsigned long t = micros();
  for (long k = 0; k < cuantos; k++) {
    if ((k & 15) == 0) {  // la velocidad se recalcula cada 16 pulsos: una división tarda unos 40 µs
      long r = k < cuantos - 1 - k ? k : cuantos - 1 - k;
      unsigned long f = (r >= rampa || rampa == 0) ? hz : hz0 + (hz - hz0) * (unsigned long)r / (unsigned long)rampa;
      periodo = 1000000UL / f;
    }
    if (uno) digitalWrite(PIN_PUL1, HIGH);
    if (dos) digitalWrite(PIN_PUL2, HIGH);
    delayMicroseconds(periodo / 2);  // mitad del tiempo en alto: le sobra a cualquier optoacoplador
    if (uno) digitalWrite(PIN_PUL1, LOW);
    if (dos) digitalWrite(PIN_PUL2, LOW);
    t += periodo;
    if ((long)(t - micros()) <= 0) t = micros();  // se atrasó: sigue desde aquí, sin amontonar pulsos
    else while ((long)(t - micros()) > 0) {}
  }
  digitalWrite(LED_BUILTIN, LOW);
}

void sentido(bool uno, bool dos, bool ida) {
  if (uno) digitalWrite(PIN_DIR1, ida ? HIGH : LOW);
  if (dos) digitalWrite(PIN_DIR2, ida ? HIGH : LOW);
  delayMicroseconds(200);
}

void cual(bool uno, bool dos) {
  Serial.print(uno && dos ? F("  Los dos motores") : uno ? F("  Motor 1") : F("  Motor 2"));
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
  cual(uno, dos);
  Serial.print(F(": una vuelta a "));
  Serial.print(rpm);
  Serial.println(F(" rpm..."));
  sentido(uno, dos, true);
  pulsos(uno, dos, PULSOS_POR_VUELTA, rpm);
  delay(500);
  Serial.println(F("  ...y de regreso."));
  sentido(uno, dos, false);
  pulsos(uno, dos, PULSOS_POR_VUELTA, rpm);
  Serial.println(F("  Listo. El eje debe quedar donde empezo."));
}

// diez idas y vueltas seguidas: si la marca del eje termina donde empezo, no se pierden pasos
void repetir(bool uno, bool dos, long rpm) {
  rpm = acotar(rpm);
  cual(uno, dos);
  Serial.print(F(": 10 idas y vueltas a "));
  Serial.print(rpm);
  Serial.println(F(" rpm. Cualquier tecla para parar."));
  for (int k = 1; k <= 10 && !Serial.available(); k++) {
    sentido(uno, dos, true);
    pulsos(uno, dos, PULSOS_POR_VUELTA, rpm);
    delay(200);
    sentido(uno, dos, false);
    pulsos(uno, dos, PULSOS_POR_VUELTA, rpm);
    delay(200);
    Serial.print(F("  "));
    Serial.print(k);
    Serial.println(F(" de 10"));
  }
  Serial.println(F("  Listo. La marca del eje debe estar donde empezo."));
}

// para el multímetro: las cuatro salidas en 5 V durante 20 s, y se mide en los bornes del driver
void medir() {
  Serial.println(F("  Las 4 salidas en 5 V durante 20 s. Cualquier tecla para terminar."));
  Serial.println(F("  Mide en los bornes de cada driver, en volts de corriente directa:"));
  Serial.println(F("  entre PUL+ y PUL-, y entre DIR+ y DIR-, debe haber de 4 a 5 V."));
  for (int k = 0; k < 4; k++) digitalWrite(SALIDAS[k], HIGH);
  digitalWrite(LED_BUILTIN, HIGH);
  for (int k = 0; k < 200 && !Serial.available(); k++) delay(100);
  for (int k = 0; k < 4; k++) digitalWrite(SALIDAS[k], LOW);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println(F("  Listo: salidas en 0 V."));
}

void ayuda() {
  Serial.println();
  Serial.println(F("Praxiboscopic - prueba de motores con Arduino"));
  Serial.println(F("  ?        esta lista"));
  Serial.println(F("  1 [rpm]  motor 1: una vuelta y de regreso (30 rpm si no dices cuantas; hasta 300)"));
  Serial.println(F("  2 [rpm]  motor 2: lo mismo"));
  Serial.println(F("  3 [rpm]  los dos a la vez"));
  Serial.println(F("  a [rpm]  motor 1: 10 idas y vueltas seguidas"));
  Serial.println(F("  b [rpm]  motor 2: 10 idas y vueltas seguidas"));
  Serial.println(F("  c [rpm]  los dos: 10 idas y vueltas seguidas"));
  Serial.println(F("  v        las 4 salidas en 5 V durante 20 s, para medir con el multimetro"));
  Serial.println();
}

void setup() {
  for (int k = 0; k < 4; k++) {
    pinMode(SALIDAS[k], OUTPUT);
    digitalWrite(SALIDAS[k], LOW);
  }
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.begin(115200);
  Serial.setTimeout(50);
  delay(300);
  ayuda();
  delay(1700);
  Serial.println(F("Prueba de arranque (el boton RESET la repite):"));
  vuelta(true, true, 30);
  while (Serial.available()) Serial.read();
}

void loop() {
  if (!Serial.available()) return;
  String s = Serial.readStringUntil('\n');
  s.trim();
  if (!s.length()) return;
  char c = s[0];
  long n = s.length() > 1 ? s.substring(1).toInt() : 0;
  Serial.print(F("> "));
  Serial.println(s);
  switch (c) {
    case '?': ayuda(); break;
    case '1': vuelta(true, false, n); break;
    case '2': vuelta(false, true, n); break;
    case '3': vuelta(true, true, n); break;
    case 'a': repetir(true, false, n); break;
    case 'b': repetir(false, true, n); break;
    case 'c': repetir(true, true, n); break;
    case 'v': medir(); break;
    default: Serial.println(F("  No conozco ese comando. Escribe ? para ver la lista.")); break;
  }
  while (Serial.available()) Serial.read();  // lo que se haya tecleado durante la prueba
}
