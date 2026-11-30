// Praxiboscopic · prueba de UN motor con un Arduino de 5 V (Uno, Nano o Mega), sin transistores.
//
// Solo mueve un motor para saber si la cadena Arduino → driver → motor funciona. No es el programa de la obra.
// Con un Arduino de 3,3 V (Due, Zero, MKR, Nano 33) no sirve así.
//
// Conexión:
//   2   → PUL+ del driver
//   3   → DIR+ del driver
//   GND → PUL− y DIR− del driver (sirven los dos GND de la tira POWER)
// ENA+ y ENA− se quedan sin cable: así el driver está habilitado. El pin 5V del Arduino no se usa.
//
// El LED «L» de la placa dice qué hace el programa:
//   destello corto cada segundo → el programa está vivo y en espera
//   encendido fijo              → están saliendo pulsos por el pin 2: el motor debe estar girando
//
// Sin tocar nada: a los 2 s da una vuelta, regresa, espera 3 s y repite, sin parar.
// Lo que escribas en el monitor serie detiene la repetición y deja los comandos.
// Monitor serie a 115200 baudios, con fin de línea «Nueva línea». No usa bibliotecas.

const int PIN_PUL = 2;  // pasos
const int PIN_DIR = 3;  // sentido

const long PULSOS_POR_VUELTA = 3200;  // DM542 en 1/16 de paso: SW5 ON, SW6 ON, SW7 OFF, SW8 ON
const unsigned long ESPERA_MS = 3000;  // pausa entre una repetición y la siguiente

bool repitiendo = true;        // la vuelta se repite sola hasta que llega algo por el monitor serie
unsigned long siguiente = 0;   // cuándo toca la próxima vuelta

// Una tanda de pulsos con rampa. Todo con enteros y contra el reloj (micros): en un Arduino de 8 bits las cuentas
// tardan, y así el tiempo que toman no alarga la vuelta. El LED «L» queda encendido mientras salen pulsos.
void pulsos(long cuantos, long rpm) {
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
    digitalWrite(PIN_PUL, HIGH);
    delayMicroseconds(periodo / 2);  // mitad del tiempo en alto: le sobra a cualquier optoacoplador
    digitalWrite(PIN_PUL, LOW);
    t += periodo;
    if ((long)(t - micros()) <= 0) t = micros();  // se atrasó: sigue desde aquí, sin amontonar pulsos
    else while ((long)(t - micros()) > 0) {}
  }
  digitalWrite(LED_BUILTIN, LOW);
}

void sentido(bool ida) {
  digitalWrite(PIN_DIR, ida ? HIGH : LOW);
  delayMicroseconds(200);
}

long acotar(long rpm) {
  if (rpm <= 0) rpm = 30;
  if (rpm < 5) rpm = 5;
  if (rpm > 300) rpm = 300;
  return rpm;
}

// una vuelta y de regreso
void vuelta(long rpm) {
  rpm = acotar(rpm);
  Serial.print(F("  Una vuelta a "));
  Serial.print(rpm);
  Serial.println(F(" rpm..."));
  sentido(true);
  pulsos(PULSOS_POR_VUELTA, rpm);
  delay(500);
  Serial.println(F("  ...y de regreso."));
  sentido(false);
  pulsos(PULSOS_POR_VUELTA, rpm);
  Serial.println(F("  Listo. El eje debe quedar donde empezo."));
}

// diez idas y vueltas seguidas: si la marca del eje termina donde empezo, no se pierden pasos
void diez(long rpm) {
  rpm = acotar(rpm);
  Serial.print(F("  10 idas y vueltas a "));
  Serial.print(rpm);
  Serial.println(F(" rpm. Cualquier tecla para parar."));
  for (int k = 1; k <= 10 && !Serial.available(); k++) {
    sentido(true);
    pulsos(PULSOS_POR_VUELTA, rpm);
    delay(200);
    sentido(false);
    pulsos(PULSOS_POR_VUELTA, rpm);
    delay(200);
    Serial.print(F("  "));
    Serial.print(k);
    Serial.println(F(" de 10"));
  }
  Serial.println(F("  Listo. La marca del eje debe estar donde empezo."));
}

// para el multímetro: las dos salidas en 5 V durante 20 s, y se mide en los bornes del driver
void medir() {
  Serial.println(F("  Pines 2 y 3 en 5 V durante 20 s. Cualquier tecla para terminar."));
  Serial.println(F("  Mide en los bornes del driver, en volts de corriente directa:"));
  Serial.println(F("  entre PUL+ y PUL-, y entre DIR+ y DIR-, debe haber de 4 a 5 V."));
  digitalWrite(PIN_PUL, HIGH);
  digitalWrite(PIN_DIR, HIGH);
  digitalWrite(LED_BUILTIN, HIGH);
  for (int k = 0; k < 200 && !Serial.available(); k++) delay(100);
  digitalWrite(PIN_PUL, LOW);
  digitalWrite(PIN_DIR, LOW);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println(F("  Listo: salidas en 0 V."));
}

void ayuda() {
  Serial.println();
  Serial.println(F("Praxiboscopic - prueba de un motor con Arduino"));
  Serial.println(F("  LED L: destello cada segundo = en espera; fijo = mandando pulsos"));
  Serial.println(F("  ?        esta lista"));
  Serial.println(F("  1 [rpm]  una vuelta y de regreso (30 rpm si no dices cuantas; hasta 300)"));
  Serial.println(F("  a [rpm]  10 idas y vueltas seguidas"));
  Serial.println(F("  r        volver a repetir la vuelta sola cada 3 s"));
  Serial.println(F("  v        pines 2 y 3 en 5 V durante 20 s, para medir con el multimetro"));
  Serial.println();
}

void setup() {
  pinMode(PIN_PUL, OUTPUT);
  pinMode(PIN_DIR, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(PIN_PUL, LOW);
  digitalWrite(PIN_DIR, LOW);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.begin(115200);
  Serial.setTimeout(50);
  delay(300);
  ayuda();
  Serial.println(F("En 2 s empieza la vuelta, y se repite sola. Escribe algo para detenerla."));
  siguiente = millis() + 2000;
}

void loop() {
  digitalWrite(LED_BUILTIN, millis() % 1000 < 40 ? HIGH : LOW);  // destello: el programa está vivo

  if (Serial.available()) {
    String s = Serial.readStringUntil('\n');
    s.trim();
    if (repitiendo) {
      repitiendo = false;
      Serial.println(F("Repeticion detenida. Escribe r para reanudarla."));
    }
    if (!s.length()) return;
    char c = s[0];
    long n = s.length() > 1 ? s.substring(1).toInt() : 0;
    Serial.print(F("> "));
    Serial.println(s);
    switch (c) {
      case '?': ayuda(); break;
      case '1': vuelta(n); break;
      case 'a': diez(n); break;
      case 'v': medir(); break;
      case 'r':
        repitiendo = true;
        siguiente = millis() + 1000;
        Serial.println(F("  La vuelta se repite sola otra vez."));
        break;
      default: Serial.println(F("  No conozco ese comando. Escribe ? para ver la lista.")); break;
    }
    while (Serial.available()) Serial.read();  // lo que se haya tecleado durante la prueba
    return;
  }

  if (repitiendo && (long)(millis() - siguiente) >= 0) {
    vuelta(30);
    siguiente = millis() + ESPERA_MS;
  }
}
