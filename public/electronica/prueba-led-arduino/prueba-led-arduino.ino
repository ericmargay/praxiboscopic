// Praxiboscopic · prueba del destello del LED de 10 W con un Arduino de 5 V (Uno, Nano o Mega).
//
// Solo prueba el MOSFET IRLZ44N y el destello. No es el programa de la obra.
// Sin IR2101: el IRLZ44N es de nivel lógico y con los 5 V del pin ya conduce por completo (25 mΩ).
// El IR2101 solo hace falta con una placa de 3,3 V, como el ESP32.
//
// Conexión (MOSFET con las letras hacia ti: de izquierda a derecha G, D y S):
//   8   → resistencia de 220 Ω → G (compuerta). Sirve una de 1 kΩ; no la de 10 Ω: el pin daría demasiada corriente.
//   G   → resistencia de 10 kΩ → tierra: con el Arduino apagado o arrancando, el LED queda apagado
//   S   → tierra (el −V de la fuente)
//   D   → el − del LED
//   +24 V, después del fusible → resistencia de 3,3 Ω 10 W → el + del LED
//   GND del Arduino → la misma tierra. Aquí las tierras sí se unen.
// El pin 5V del Arduino no se usa. El 13 no sirve para esto: el Arduino lo deja encendido al arrancar y,
// con el LED conectado, lo quemaría.
//
// El LED «L» de la placa dice qué hace el programa:
//   destello corto cada segundo → el programa está vivo y en espera: el LED de 10 W debe estar APAGADO
//   encendido fijo              → están saliendo destellos por el pin 8: el LED de 10 W debe verse tenue
// Si el LED de 10 W enciende con el «L» en espera, desenchufa la fuente de inmediato.
//
// Sin tocar nada: a los 5 s manda 3 s de destellos de 100 µs, espera 5 s y repite, sin parar.
// Lo que escribas en el monitor serie detiene la repetición y deja los comandos.
// Monitor serie a 115200 baudios, con fin de línea «Nueva línea». No usa bibliotecas.

const int PIN_LED = 8;  // a la compuerta del MOSFET por 220 Ω: en alto, el LED enciende

const long LED_US_MAX = 500;               // ningún destello de prueba dura más
const unsigned long PERIODO_US = 41667;    // 24 destellos por segundo
const int DESTELLOS = 72;                  // 3 segundos
const unsigned long ESPERA_MS = 5000;      // pausa entre una repetición y la siguiente

// Medición de la corriente con el multímetro: a 24 por segundo la lectura salta, a 200 por segundo queda quieta.
const int MEDIR_US = 100;
const unsigned long MEDIR_PERIODO_US = 5000;  // 200 destellos por segundo: luz el 2 % del tiempo
const unsigned long MEDIR_MAX_MS = 30000;

bool repitiendo = true;       // los destellos se repiten solos hasta que llega algo por el monitor serie
unsigned long siguiente = 0;  // cuándo toca la próxima tanda

// Una tanda de destellos. Cada destello se manda con las interrupciones apagadas: así nada lo alarga.
void destellos(long us) {
  if (us <= 0) us = 100;
  if (us < 20) us = 20;
  if (us > LED_US_MAX) us = LED_US_MAX;
  Serial.print(F("  72 destellos de "));
  Serial.print(us);
  Serial.println(F(" microsegundos, 24 por segundo. No mires el LED de frente."));
  digitalWrite(LED_BUILTIN, HIGH);
  unsigned long t = micros();
  for (int k = 0; k < DESTELLOS && !Serial.available(); k++) {
    noInterrupts();
    digitalWrite(PIN_LED, HIGH);
    delayMicroseconds(us);
    digitalWrite(PIN_LED, LOW);
    interrupts();
    t += PERIODO_US;
    while ((long)(t - micros()) > 0) {}
  }
  digitalWrite(PIN_LED, LOW);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println(F("  Listo."));
}

// Destellos de 100 µs a 200 por segundo, para medir la corriente con el multímetro en la resistencia de 3,3 Ω.
// El multímetro promedia: marca el voltaje del destello por el 2 % del tiempo. Con 3,6 A de pico, unos 245 mV.
void medir() {
  Serial.println(F("  Destellos de 100 us, 200 por segundo, hasta 30 s o hasta que escribas algo. No mires el LED."));
  Serial.println(F("  Multimetro en DC volts, escala de 2 V, con las puntas en las dos terminales de la resistencia de 3,3 ohms."));
  Serial.println(F("  Con 3,6 A en cada destello marca unos 245 mV. Corriente del destello en amperes = mV / 68."));
  digitalWrite(LED_BUILTIN, HIGH);
  unsigned long inicio = millis();
  unsigned long t = micros();
  while (!Serial.available() && millis() - inicio < MEDIR_MAX_MS) {
    noInterrupts();
    digitalWrite(PIN_LED, HIGH);
    delayMicroseconds(MEDIR_US);
    digitalWrite(PIN_LED, LOW);
    interrupts();
    t += MEDIR_PERIODO_US;
    while ((long)(t - micros()) > 0) {}
  }
  digitalWrite(PIN_LED, LOW);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println(F("  Listo."));
}

// espera una línea del monitor serie, hasta cierto tiempo
String linea(unsigned long esperaMs) {
  unsigned long fin = millis() + esperaMs;
  while ((long)(fin - millis()) > 0) {
    if (Serial.available()) {
      String s = Serial.readStringUntil('\n');
      s.trim();
      if (s.length()) return s;
    }
    delay(10);
  }
  return "";
}

// compuerta en alto 3 segundos, para medirla con el multímetro. Solo sin LED: con él, quedaría encendido fijo.
void compuerta() {
  Serial.println(F("  Esta prueba deja la compuerta del MOSFET en alto 3 segundos."));
  Serial.println(F("  El LED NO debe estar conectado: quedaria encendido fijo y se quemaria. Escribe s para seguir."));
  String r = linea(20000);
  if (r != "s" && r != "S") {
    Serial.println(F("  Cancelado."));
    return;
  }
  Serial.println(F("  En alto: la compuerta (pata G) debe medir de 4,5 a 5 V contra la tierra..."));
  digitalWrite(LED_BUILTIN, HIGH);
  digitalWrite(PIN_LED, HIGH);
  delay(3000);
  digitalWrite(PIN_LED, LOW);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println(F("  ...y en bajo: 0 V."));
}

void ayuda() {
  Serial.println();
  Serial.println(F("Praxiboscopic - prueba del LED con Arduino"));
  Serial.println(F("  LED L: destello cada segundo = en espera; fijo = mandando destellos"));
  Serial.println(F("  ?        esta lista"));
  Serial.println(F("  g        compuerta del MOSFET en alto 3 s (solo SIN el LED)"));
  Serial.println(F("  l [us]   destellos del LED: 100 microsegundos si no dices cuantos; maximo 500"));
  Serial.println(F("  m        medir la corriente del destello con el multimetro (200 destellos por segundo)"));
  Serial.println(F("  r        volver a repetir los destellos solos cada 5 s"));
  Serial.println();
}

void setup() {
  // lo primero: el LED apagado
  digitalWrite(PIN_LED, LOW);
  pinMode(PIN_LED, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.begin(115200);
  Serial.setTimeout(50);
  delay(300);
  ayuda();
  Serial.println(F("En 5 s empiezan los destellos, y se repiten solos. Escribe algo para detenerlos."));
  siguiente = millis() + 5000;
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
      case 'g': compuerta(); break;
      case 'l': destellos(n); break;
      case 'm': medir(); break;
      case 'r':
        repitiendo = true;
        siguiente = millis() + 1000;
        Serial.println(F("  Los destellos se repiten solos otra vez."));
        break;
      default: Serial.println(F("  No conozco ese comando. Escribe ? para ver la lista.")); break;
    }
    while (Serial.available()) Serial.read();  // lo que se haya tecleado durante la prueba
    return;
  }

  if (repitiendo && (long)(millis() - siguiente) >= 0) {
    destellos(100);
    siguiente = millis() + ESPERA_MS;
  }
}
