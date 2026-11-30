// Praxiboscopic · las velocidades de la obra con los DOS motores, con los mismos pines de prueba-tambores-arduino.
//
// Para cuando un motor vibra en vez de girar: mueve cada motor por separado, primero lento y luego a las cuatro
// velocidades de la obra con la rampa de 2 m/s², y al final los dos juntos. Así se ve cuál motor falla y desde qué
// velocidad. No lee los sensores (pueden quedarse conectados) y no usa bibliotecas.
//
// Conexión: la de prueba-tambores-arduino, sin mover nada (en el Mega, lo del 10 va al 12 y lo del 9 al 11)
//   Driver 1 (motor 1):  10 → PUL+    3 → DIR+    GND → PUL− y DIR−
//   Driver 2 (motor 2):   9 → PUL+    5 → DIR+    GND → PUL− y DIR−
// ENA+ y ENA− sin cable. Driver: SW5 ON, SW6 ON, SW7 OFF, SW8 ON (3200 pulsos por vuelta).
// Con un solo driver basta conectar ese: el otro canal manda pulsos sin que nadie los reciba.
//
// Las velocidades (ADR-0011): el núcleo del tambor da 9 cuadros de 36 mm por vuelta, así que
//    6 fps =  40 rpm    15 fps = 100 rpm    24 fps = 160 rpm    30 fps = 200 rpm (el tope de la obra)
// Con película enrollada el tambor gira algo más lento (151 rpm a 24 fps, lleno): aquí va el caso más rápido.
//
// Sin tocar nada empieza a los 3 s, y se repite:
//   1. motor 1: una vuelta lenta (20 rpm, 3 s) de ida y otra de regreso; después 6, 15, 24 y 30 fps, y en cada una
//      3 vueltas de ida y 3 de regreso
//   2. motor 2: lo mismo
//   3. los dos juntos, a las cuatro velocidades
// Pega una marca de cinta en cada eje: al final de cada prueba debe quedar donde empezó. Si no, se perdieron pasos.
// El Arduino solo sabe los pulsos que manda; si el motor los siguió, lo dice la marca.
// La ida es DIR en alto, el sentido de la mano 1: bien conectados, los dos ejes giran en sentido horario vistos desde
// arriba (desde la punta del eje). Para revisar el sentido con las manos está prueba-manos-simuladas-arduino.
//
// Cómo leerlo:
//   - vibra o tiembla sin girar desde la vuelta lenta → no es la velocidad: un cable de bobina flojo o cruzado, o el
//     driver
//   - gira lento pero zumba, chilla o se traba a 24 o 30 fps → le falta fuerza: la corriente del driver, la rampa
//     (comando a) o lo que esté cargando
//   - gira bien aquí y vibra con prueba-tambores → el problema está en ese programa
//
// El LED «L» de la placa:
//   destello corto cada segundo → en espera
//   encendido fijo              → salen pulsos
//
// Monitor serie a 115200 baudios, con fin de línea «Nueva línea». Lo que escribas detiene la repetición. Comandos:
//   ?            esta lista
//   1, 2 o d     elegir el motor 1, el 2 o los dos para lo que sigue; da la vuelta lenta de ida y regreso
//   l            la vuelta lenta otra vez
//   s            las cuatro velocidades
//   f fps [n]    una velocidad, n vueltas de ida y de regreso (24 fps y 3 vueltas si no dices)
//   c fps        girar sin parar; cualquier tecla frena con la rampa
//   m            margen: de 30 a 40 fps de 2 en 2, para ver dónde se traba
//   a mm/s2      la rampa: 2000 es la de la obra; con 1000 arranca y frena la mitad de brusco
//   v            PUL y DIR de lo elegido en 5 V durante 20 s, para el multímetro
//   r            volver a repetir todo solo

#include <stdlib.h>

// ---------- pines (los de prueba-tambores-arduino) ----------

#if defined(__AVR_ATmega2560__) || defined(__AVR_ATmega1280__)
const uint8_t PIN_PUL[2] = { 12, 11 };  // OC1B y OC1A del Mega
#elif defined(__AVR_ATmega328P__) || defined(__AVR_ATmega168__)
const uint8_t PIN_PUL[2] = { 10, 9 };   // OC1B y OC1A del Uno y del Nano
#else
#error "Este programa usa el Timer1 de un Arduino Uno, Nano o Mega"
#endif
const uint8_t PIN_DIR[2] = { 3, 5 };
// El pin 4 (SHUT del sensor 2) no se toca: queda como entrada y el sensor, encendido.

// ---------- la obra ----------

const float PULSOS_POR_VUELTA = 3200;  // DM542: SW5 ON, SW6 ON, SW7 OFF, SW8 ON
const float CUADROS_POR_VUELTA = 9;    // núcleo de Ø103,1 mm, cuadros de 36 mm
const float MM_POR_VUELTA = 324;       // 9 × 36
const float F0 = 400;                  // arranque: 400 pulsos/s (7,5 rpm), sin rampa
const float FPS_MAX = 40;              // 267 rpm: más de lo que pide la obra, para ver el margen
const float F_MAX = 14300;             // pulsos/s: un poco más que 40 fps
const float RPM_LENTA = 20;            // la vuelta lenta: 3 s
const int VUELTAS = 3;                 // por cada velocidad, de ida y de regreso
const unsigned long ESPERA_MS = 5000;  // entre una repetición y la siguiente
const int SECUENCIA[] = { 6, 15, 24, 30 };

float acelMm = 2000;                                  // mm/s²: la rampa de la obra; se cambia con «a»
float A = acelMm / MM_POR_VUELTA * PULSOS_POR_VUELTA;  // la misma, en pulsos/s² (19 753)
uint8_t elegidos = 3;                                 // bit 0: motor 1; bit 1: motor 2
bool repitiendo = true;
unsigned long siguiente = 0;
float medido[2] = { 0, 0 };  // pulsos/s en el tramo constante de la última prueba (0: no hubo tramo)

float hzDe(float fps) { return fps * PULSOS_POR_VUELTA / CUADROS_POR_VUELTA; }
float rpmDe(float fps) { return fps * 60 / CUADROS_POR_VUELTA; }

// ---------- los pulsos: Timer1 libre a 2 MHz, un canal por motor en modo «toggle» ----------
// Como en prueba-tambores-arduino: cada comparación invierte el pin por sí sola y la interrupción solo programa el
// siguiente cambio. Además cuenta los pulsos y se detiene sola al dar los pedidos, así que cada prueba termina exacta.
// Motor 1 = canal B (OCR1B), motor 2 = canal A (OCR1A).

struct Canal {
  volatile long faltan;     // pulsos por dar; al llegar a 0 el canal se suelta solo
  volatile long hechos;     // pulsos dados desde que arrancó
  volatile uint16_t medio;  // medio periodo, en ticks de 0,5 µs...
  volatile uint8_t frac;    // ...y su fracción en 1/256 de tick
  volatile uint8_t acum;
  volatile bool alto;       // el pin está en alto
  volatile bool corriendo;
};
Canal canal[2];

#define CANAL_ISR(VECT, I, OCR, COMBITS, OCIE)  \
  ISR(VECT) {                                   \
    Canal &c = canal[I];                        \
    c.alto = !c.alto;                           \
    if (!c.alto) {                              \
      c.hechos++;                               \
      if (--c.faltan <= 0) {                    \
        TCCR1A &= ~(COMBITS);                   \
        TIMSK1 &= ~_BV(OCIE);                   \
        c.corriendo = false;                    \
        return;                                 \
      }                                         \
    }                                           \
    uint16_t d = c.medio;                       \
    uint8_t a = c.acum + c.frac;                \
    if (a < c.acum) d++;                        \
    c.acum = a;                                 \
    uint16_t sig = OCR + d;                     \
    if ((int16_t)(sig - TCNT1) < 8) sig = TCNT1 + 8; /* se atrasó: no esperar una vuelta del timer */ \
    OCR = sig;                                  \
  }

CANAL_ISR(TIMER1_COMPB_vect, 0, OCR1B, _BV(COM1B1) | _BV(COM1B0), OCIE1B)
CANAL_ISR(TIMER1_COMPA_vect, 1, OCR1A, _BV(COM1A1) | _BV(COM1A0), OCIE1A)

void fijarHz(uint8_t i, float hz) {
  if (hz > F_MAX) hz = F_MAX;
  float medio = 1000000.0 / hz;  // 2 MHz / hz / 2
  if (medio > 65000) medio = 65000;
  uint16_t m = (uint16_t)medio;
  uint8_t fr = (uint8_t)((medio - m) * 256);
  noInterrupts();
  canal[i].medio = m;
  canal[i].frac = fr;
  interrupts();
}

void arrancar(uint8_t i, bool ida, float hz, long n) {
  digitalWrite(PIN_DIR[i], ida ? HIGH : LOW);
  delayMicroseconds(10);  // el DM542 pide 5 µs entre DIR y el pulso
  fijarHz(i, hz);
  noInterrupts();
  Canal &c = canal[i];
  c.faltan = n;
  c.hechos = 0;
  c.alto = false;
  c.acum = 0;
  c.corriendo = true;
  if (i == 0) {
    OCR1B = TCNT1 + 40;
    TIFR1 = _BV(OCF1B);
    TCCR1A |= _BV(COM1B0);
    TIMSK1 |= _BV(OCIE1B);
  } else {
    OCR1A = TCNT1 + 40;
    TIFR1 = _BV(OCF1A);
    TCCR1A |= _BV(COM1A0);
    TIMSK1 |= _BV(OCIE1A);
  }
  interrupts();
}

// La velocidad según lo recorrido y lo que falta: sube y baja con la misma rampa, f = √(F0² + 2·a·d), y llega al
// último pulso ya despacio.
float hzRampa(uint8_t i, float hz, long *hechos) {
  long h, q;
  noInterrupts();
  h = canal[i].hechos;
  q = canal[i].faltan;
  interrupts();
  if (hechos) *hechos = h;
  long d = h < q ? h : q;
  float f = sqrt(F0 * F0 + 2 * A * d);
  return f < hz ? f : hz;
}

// Un número exacto de pulsos en los motores de la máscara m, todos a la vez. Mide el ritmo de pulsos en el tramo
// a velocidad constante (medido[]).
void mover(uint8_t m, long n, float hz, bool ida) {
  if (hz > F_MAX) hz = F_MAX;
  long h0[2] = { -1, -1 }, h1[2] = { -1, -1 };
  unsigned long t0[2] = { 0, 0 }, t1[2] = { 0, 0 };
  for (uint8_t i = 0; i < 2; i++)
    if (m & (1 << i)) arrancar(i, ida, hz < F0 ? hz : F0, n);
  digitalWrite(LED_BUILTIN, HIGH);
  while (canal[0].corriendo || canal[1].corriendo) {
    for (uint8_t i = 0; i < 2; i++) {
      if (!canal[i].corriendo) continue;
      long h;
      float f = hzRampa(i, hz, &h);
      fijarHz(i, f);
      if (f >= hz) {  // tramo constante
        unsigned long t = micros();
        if (h0[i] < 0) {
          h0[i] = h;
          t0[i] = t;
        }
        h1[i] = h;
        t1[i] = t;
      }
    }
  }
  digitalWrite(LED_BUILTIN, LOW);
  for (uint8_t i = 0; i < 2; i++) {
    medido[i] = (h1[i] - h0[i] > 100 && t1[i] != t0[i]) ? (h1[i] - h0[i]) * 1000000.0 / (float)(t1[i] - t0[i]) : 0;
  }
}

// ---------- las pruebas ----------

void titulo(uint8_t m) {
  if (m == 3) {
    Serial.println(F("Los dos motores a la vez"));
    return;
  }
  uint8_t i = m == 1 ? 0 : 1;
  Serial.print(F("Motor "));
  Serial.print(i + 1);
  Serial.print(F(" (PUL en "));
  Serial.print(PIN_PUL[i]);
  Serial.print(F(", DIR en "));
  Serial.print(PIN_DIR[i]);
  Serial.println(F(")"));
}

void reportar(uint8_t m, const __FlashStringHelper *que, float hz) {
  for (uint8_t i = 0; i < 2; i++) {
    if (!(m & (1 << i))) continue;
    Serial.print(F("    "));
    Serial.print(que);
    Serial.print(F(", motor "));
    Serial.print(i + 1);
    if (medido[i] <= 0) {
      Serial.println(F(": muy corto para medir."));
      continue;
    }
    Serial.print(F(": pulsos a "));
    Serial.print(medido[i] * 60 / PULSOS_POR_VUELTA, 1);
    Serial.print(F(" rpm ("));
    Serial.print(medido[i] / hz * 100, 1);
    Serial.println(F(" % de lo pedido)."));
  }
}

float acotar(float fps) {
  if (fps <= 0) fps = 24;
  if (fps < 1) fps = 1;
  if (fps > FPS_MAX) fps = FPS_MAX;
  return fps;
}

void lenta(uint8_t m) {
  float hz = RPM_LENTA / 60 * PULSOS_POR_VUELTA;
  Serial.println(F("  Vuelta lenta: 20 rpm, 3 s de ida y 3 de regreso. Si aqui vibra sin girar, no es la velocidad."));
  mover(m, (long)PULSOS_POR_VUELTA, hz, true);
  delay(500);
  mover(m, (long)PULSOS_POR_VUELTA, hz, false);
}

// ida y regreso a una velocidad, con la marca del eje de vuelta donde empezó
void prueba(uint8_t m, float fps, int vueltas) {
  fps = acotar(fps);
  if (vueltas <= 0) vueltas = VUELTAS;
  float hz = hzDe(fps);
  Serial.print(F("  "));
  Serial.print(fps, 0);
  Serial.print(F(" fps = "));
  Serial.print(rpmDe(fps), 0);
  Serial.print(F(" rpm = "));
  Serial.print(hz, 0);
  Serial.print(F(" pulsos/s; "));
  Serial.print(vueltas);
  Serial.println(F(" vueltas de ida y de regreso."));
  long n = (long)vueltas * (long)PULSOS_POR_VUELTA;
  mover(m, n, hz, true);
  reportar(m, F("ida"), hz);
  delay(500);
  mover(m, n, hz, false);
  reportar(m, F("regreso"), hz);
}

void velocidades(uint8_t m) {
  for (int k = 0; k < 4 && !Serial.available(); k++) {
    prueba(m, SECUENCIA[k], VUELTAS);
    delay(800);
  }
}

// lo que corre solo: cada motor por separado y después los dos juntos
void todo() {
  for (uint8_t m = 1; m <= 3 && !Serial.available(); m++) {
    titulo(m);
    if (m != 3) {
      lenta(m);
      delay(800);
    }
    velocidades(m);
  }
  Serial.println(F("Listo. Cada marca debe estar donde empezo."));
}

// de 30 a 40 fps, de 2 en 2: si el motor se traba o chilla, ahí está su tope. 6 vueltas para que a 40 fps quede tramo
// constante después de la rampa.
void margen(uint8_t m) {
  Serial.println(F("  Margen: de 30 a 40 fps de 2 en 2. Cualquier tecla para parar."));
  for (int fps = 30; fps <= 40 && !Serial.available(); fps += 2) {
    prueba(m, fps, 6);
    delay(800);
  }
  Serial.println(F("  Listo. Si en alguna se trabo, el tope esta debajo de esa."));
}

// gira sin parar hasta que llega algo por el monitor serie, y frena con la rampa. Sirve para escuchar el motor.
void continuo(uint8_t m, float fps) {
  fps = acotar(fps);
  float hz = hzDe(fps);
  Serial.print(F("  Girando a "));
  Serial.print(fps, 0);
  Serial.print(F(" fps ("));
  Serial.print(rpmDe(fps), 0);
  Serial.println(F(" rpm). Cualquier tecla frena."));
  for (uint8_t i = 0; i < 2; i++)
    if (m & (1 << i)) arrancar(i, true, hz < F0 ? hz : F0, 2000000000L);
  digitalWrite(LED_BUILTIN, HIGH);
  bool frenando = false;
  unsigned long tRep = millis() + 2000, tIni = micros();
  long hIni[2] = { 0, 0 };
  while (canal[0].corriendo || canal[1].corriendo) {
    if (!frenando && Serial.available()) {
      frenando = true;
      for (uint8_t i = 0; i < 2; i++) {
        if (!canal[i].corriendo) continue;
        float f = hzRampa(i, hz, NULL);
        long nFreno = (long)((f * f - F0 * F0) / (2 * A)) + 1;  // los pulsos que pide la rampa para bajar a F0
        noInterrupts();
        if (canal[i].faltan > nFreno) canal[i].faltan = nFreno;
        interrupts();
      }
    }
    for (uint8_t i = 0; i < 2; i++)
      if (canal[i].corriendo) fijarHz(i, hzRampa(i, hz, NULL));
    if (!frenando && (long)(millis() - tRep) >= 0) {  // cada 2 s, el ritmo de pulsos que salió
      unsigned long t = micros();
      for (uint8_t i = 0; i < 2; i++) {
        if (!(m & (1 << i))) continue;
        long h;
        noInterrupts();
        h = canal[i].hechos;
        interrupts();
        Serial.print(F("    motor "));
        Serial.print(i + 1);
        Serial.print(F(": pulsos a "));
        Serial.print((h - hIni[i]) * 60000000.0 / PULSOS_POR_VUELTA / (float)(t - tIni), 1);
        Serial.println(F(" rpm"));
        hIni[i] = h;
      }
      tIni = t;
      tRep = millis() + 2000;
    }
  }
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println(F("  Detenido."));
}

// para el multímetro: PUL y DIR en 5 V durante 20 s, y se mide en los bornes del driver
void medir(uint8_t m) {
  Serial.println(F("  PUL y DIR en 5 V durante 20 s. Cualquier tecla para terminar."));
  Serial.println(F("  Mide en los bornes del driver, en volts de corriente directa:"));
  Serial.println(F("  entre PUL+ y PUL-, y entre DIR+ y DIR-, debe haber de 4 a 5 V."));
  for (uint8_t i = 0; i < 2; i++) {
    if (!(m & (1 << i))) continue;
    digitalWrite(PIN_PUL[i], HIGH);
    digitalWrite(PIN_DIR[i], HIGH);
  }
  digitalWrite(LED_BUILTIN, HIGH);
  for (int k = 0; k < 200 && !Serial.available(); k++) delay(100);
  for (uint8_t i = 0; i < 2; i++) {
    digitalWrite(PIN_PUL[i], LOW);
    digitalWrite(PIN_DIR[i], LOW);
  }
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println(F("  Listo: salidas en 0 V."));
}

void rampa(float mm) {
  if (mm >= 100 && mm <= 10000) {
    acelMm = mm;
    A = acelMm / MM_POR_VUELTA * PULSOS_POR_VUELTA;
  } else if (mm != 0) {
    Serial.println(F("  La rampa va de 100 a 10000 mm/s2."));
  }
  Serial.print(F("  Rampa: "));
  Serial.print(acelMm, 0);
  Serial.print(F(" mm/s2: de 0 a 24 fps en "));
  Serial.print(864 / acelMm, 2);
  Serial.println(F(" s."));
}

void ayuda() {
  Serial.println();
  Serial.println(F("Praxiboscopic - velocidades de la obra con los dos motores (pines de prueba-tambores)"));
  Serial.println(F("  LED L: destello cada segundo = en espera; fijo = salen pulsos"));
  Serial.println(F("  6 fps = 40 rpm, 15 = 100, 24 = 160, 30 = 200 (el tope de la obra)"));
  Serial.println(F("  ?            esta lista"));
  Serial.println(F("  1, 2 o d     elegir el motor 1, el 2 o los dos; da la vuelta lenta de ida y regreso"));
  Serial.println(F("  l            la vuelta lenta (20 rpm)"));
  Serial.println(F("  s            las cuatro velocidades: 6, 15, 24 y 30 fps, ida y regreso"));
  Serial.println(F("  f fps [n]    una velocidad, n vueltas de ida y de regreso (24 fps y 3 vueltas si no dices)"));
  Serial.println(F("  c fps        girar sin parar a esa velocidad; cualquier tecla frena"));
  Serial.println(F("  m            margen: de 30 a 40 fps de 2 en 2"));
  Serial.println(F("  a mm/s2      la rampa (2000 la de la obra; 1000 la mitad de brusca)"));
  Serial.println(F("  v            PUL y DIR en 5 V durante 20 s, para medir con el multimetro"));
  Serial.println(F("  r            volver a repetir todo solo"));
  Serial.print(F("  Elegido ahora: "));
  if (elegidos == 3) Serial.println(F("los dos motores"));
  else {
    Serial.print(F("motor "));
    Serial.println(elegidos == 1 ? 1 : 2);
  }
  Serial.println();
}

// una línea del monitor serie, hasta «Nueva línea» o 50 ms sin nada
int leerLinea(char *buf, int max) {
  int n = 0;
  unsigned long t = millis();
  while ((long)(millis() - t) < 50) {
    int c = Serial.read();
    if (c < 0) continue;
    if (c == '\n' || c == '\r') {
      if (n) break;
      continue;
    }
    if (n < max - 1) buf[n++] = (char)c;
    t = millis();
  }
  buf[n] = 0;
  return n;
}

void comando(char *s) {
  while (*s == ' ') s++;
  if (!*s) return;
  char c = *s;
  char *p = s + 1;
  float a = strtod(p, &p);
  int b = (int)strtol(p, NULL, 10);
  Serial.print(F("> "));
  Serial.println(s);
  switch (c) {
    case '?': ayuda(); break;
    case '1':
    case '2':
    case 'd':
      elegidos = c == '1' ? 1 : c == '2' ? 2 : 3;
      titulo(elegidos);
      lenta(elegidos);
      break;
    case 'l': lenta(elegidos); break;
    case 's':
      titulo(elegidos);
      velocidades(elegidos);
      Serial.println(F("  Listo."));
      break;
    case 'f': prueba(elegidos, a, b); break;
    case 'c': continuo(elegidos, a); break;
    case 'm': margen(elegidos); break;
    case 'a': rampa(a); break;
    case 'v': medir(elegidos); break;
    case 'r':
      repitiendo = true;
      siguiente = millis() + 1000;
      Serial.println(F("  Todo se repite solo otra vez."));
      break;
    default: Serial.println(F("  No conozco ese comando. Escribe ? para ver la lista.")); break;
  }
}

void setup() {
  for (uint8_t i = 0; i < 2; i++) {
    digitalWrite(PIN_PUL[i], LOW);
    pinMode(PIN_PUL[i], OUTPUT);
    pinMode(PIN_DIR[i], OUTPUT);
    digitalWrite(PIN_DIR[i], LOW);
  }
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
  // Timer1 corriendo libre a 2 MHz (16 MHz / 8), sin PWM: lo usan los dos canales de pulsos
  noInterrupts();
  TCCR1A = 0;
  TCCR1B = _BV(CS11);
  TIMSK1 = 0;
  interrupts();
  Serial.begin(115200);
  delay(300);
  ayuda();
  Serial.println(F("En 3 s empieza: motor 1, motor 2 y los dos juntos, y se repite. Escribe algo para detenerlo."));
  siguiente = millis() + 3000;
}

void loop() {
  digitalWrite(LED_BUILTIN, millis() % 1000 < 40 ? HIGH : LOW);  // destello: el programa está vivo

  if (Serial.available()) {
    char buf[32];
    int n = leerLinea(buf, sizeof buf);
    if (repitiendo) {
      repitiendo = false;
      Serial.println(F("Repeticion detenida. Escribe r para reanudarla."));
    }
    if (n) comando(buf);
    while (Serial.available()) Serial.read();
    return;
  }

  if (repitiendo && (long)(millis() - siguiente) >= 0) {
    todo();
    siguiente = millis() + ESPERA_MS;
  }
}
