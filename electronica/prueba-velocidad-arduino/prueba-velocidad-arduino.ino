// Praxiboscopic · prueba de las velocidades de la obra con UN motor y un Arduino de 5 V (Uno, Nano o Mega).
//
// Mueve el motor a las velocidades de la mesa de dos tambores, con la misma rampa, y mide si el Arduino alcanza el
// ritmo de pulsos. No es el programa de la obra: no lee manos ni destella el LED.
//
// Conexión (la misma de prueba-un-motor-arduino):
//   2   → PUL+ del driver
//   3   → DIR+ del driver
//   GND → PUL− y DIR− del driver
// ENA+ y ENA− sin cable. El pin 5V del Arduino no se usa.
// Driver: SW5 ON, SW6 ON, SW7 OFF, SW8 ON (3200 pulsos por vuelta). La corriente, como esté (1,00 A sin tambor).
//
// Las cuentas de la obra (ADR-0011): el núcleo del tambor da 9 cuadros de 36 mm por vuelta, así que
//    6 fps =  40 rpm    15 fps = 100 rpm    24 fps = 160 rpm    30 fps = 200 rpm (el tope)
// y la película acelera a 2 m/s² (de 0 a 24 fps en menos de medio segundo).
//
// El LED «L» de la placa:
//   destello corto cada segundo → en espera
//   encendido fijo              → el motor está girando
//
// Sin tocar nada: a los 3 s recorre 6, 15, 24 y 30 fps; en cada una da 3 vueltas, regresa 3, espera 5 s y repite.
// Haz una marca en el eje (cinta): al terminar cada velocidad debe quedar donde empezó; si no, se perdieron pasos.
// Lo que escribas en el monitor serie detiene la repetición y deja los comandos.
// Monitor serie a 115200 baudios, con fin de línea «Nueva línea». No usa bibliotecas.

const int PIN_PUL = 2;  // pasos
const int PIN_DIR = 3;  // sentido

const long PULSOS_POR_VUELTA = 3200;
const float CUADROS_POR_VUELTA = 9;                // núcleo de Ø103,1 mm, cuadros de 36 mm
const float MM_POR_VUELTA = 324;                   // 9 × 36
const float ACEL_MM_S2 = 2000;                     // la rampa de la obra
const float ACEL = ACEL_MM_S2 / MM_POR_VUELTA * PULSOS_POR_VUELTA;  // 19 753 pulsos/s²
const float F0 = 400;                              // arranque: 400 pulsos/s (7,5 rpm), sin rampa
const float FPS_MAX = 40;                          // 267 rpm: más de lo que pide la obra, para ver el margen
const int VUELTAS = 3;                             // por cada velocidad, de ida y de regreso
const unsigned long ESPERA_MS = 5000;
const int SECUENCIA[] = { 6, 15, 24, 30 };

bool repitiendo = true;
unsigned long siguiente = 0;

float hzDe(float fps) { return fps * PULSOS_POR_VUELTA / CUADROS_POR_VUELTA; }
float rpmDe(float fps) { return fps * 60 / CUADROS_POR_VUELTA; }

float acotar(float fps) {
  if (fps <= 0) fps = 24;
  if (fps < 1) fps = 1;
  if (fps > FPS_MAX) fps = FPS_MAX;
  return fps;
}

void sentido(bool ida) {
  digitalWrite(PIN_DIR, ida ? HIGH : LOW);
  delayMicroseconds(200);
}

// Un pulso de 10 µs: el DM542 pide al menos 2,5.
inline void pulso() {
  digitalWrite(PIN_PUL, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_PUL, LOW);
}

// Un número exacto de pulsos: sube con la rampa, sigue a la velocidad pedida y baja con la misma rampa, para
// terminar quieto donde debe. La velocidad se calcula por la distancia: f = √(F0² + 2·a·d). Mide el tramo a
// velocidad constante y dice qué tan cerca quedó del ritmo pedido; devuelve los fps medidos (0 si no hubo tramo).
float mover(long cuantos, float fps) {
  float hz = hzDe(fps);
  long rampa = (long)((hz * hz - F0 * F0) / (2 * ACEL)) + 16;  // pulsos de subida, con holgura
  long k0 = -1, k1 = -1;
  if (hz > F0 && 2 * rampa < cuantos) {
    k0 = rampa;
    k1 = cuantos - rampa;
  }
  unsigned long t0 = 0, t1 = 0;
  long tarde = 0;  // pulsos atrasados en el tramo constante
  const unsigned long periodoCrucero = (unsigned long)(1000000.0 / hz);
  unsigned long periodo = (unsigned long)(1000000.0 / F0);
  digitalWrite(LED_BUILTIN, HIGH);
  unsigned long t = micros();
  for (long k = 0; k < cuantos; k++) {
    if (k == k0) t0 = micros();
    if (k == k1) t1 = micros();
    pulso();
    // la cuenta del siguiente periodo se hace mientras se espera el pulso que sigue. Una raíz y una división tardan
    // casi 100 µs en un Arduino de 8 bits, así que solo se hacen en las rampas, cada 16 pulsos; en el tramo
    // constante el periodo ya está calculado.
    long d = k < cuantos - k ? k : cuantos - k;
    if (d >= rampa) {
      periodo = periodoCrucero;
    } else if ((k & 15) == 0) {
      float f = sqrt(F0 * F0 + 2 * ACEL * d);
      if (f > hz) f = hz;
      periodo = (unsigned long)(1000000.0 / f);
    }
    t += periodo;
    if ((long)(t - micros()) <= 0) {  // se atrasó: sigue desde aquí, sin amontonar pulsos
      t = micros();
      if (d >= rampa) tarde++;
    } else {
      while ((long)(t - micros()) > 0) {}
    }
  }
  digitalWrite(LED_BUILTIN, LOW);
  if (tarde > 0) {
    Serial.print(F("    Ojo: a velocidad constante el Arduino se atraso en "));
    Serial.print(tarde);
    Serial.println(F(" pulsos: a esta velocidad no alcanza."));
  }
  if (k0 < 0 || t1 <= t0) return 0;
  float medido = (k1 - k0) * 1000000.0 / (t1 - t0);  // pulsos por segundo
  return medido * CUADROS_POR_VUELTA / PULSOS_POR_VUELTA;
}

void reportar(const __FlashStringHelper* que, float pedido, float medido) {
  Serial.print(F("    "));
  Serial.print(que);
  if (medido <= 0) {
    Serial.println(F(": muy corto para medir."));
    return;
  }
  Serial.print(F(": medido "));
  Serial.print(medido, 2);
  Serial.print(F(" fps ("));
  Serial.print(medido / pedido * 100, 1);
  Serial.println(F(" % de lo pedido)."));
}

// ida y regreso a una velocidad, con la marca del eje de vuelta donde empezó
void prueba(float fps, int vueltas) {
  fps = acotar(fps);
  if (vueltas <= 0) vueltas = VUELTAS;
  Serial.print(F("  "));
  Serial.print(fps, 0);
  Serial.print(F(" fps = "));
  Serial.print(rpmDe(fps), 0);
  Serial.print(F(" rpm = "));
  Serial.print(hzDe(fps), 0);
  Serial.print(F(" pulsos/s; "));
  Serial.print(vueltas);
  Serial.println(F(" vueltas de ida y de regreso."));
  long n = (long)vueltas * PULSOS_POR_VUELTA;
  sentido(true);
  reportar(F("ida"), fps, mover(n, fps));
  delay(500);
  sentido(false);
  reportar(F("regreso"), fps, mover(n, fps));
}

void secuencia() {
  Serial.println(F("Las cuatro velocidades de la obra. La marca del eje debe volver a su lugar en cada una."));
  for (int i = 0; i < 4 && !Serial.available(); i++) {
    prueba(SECUENCIA[i], VUELTAS);
    delay(800);
  }
  Serial.println(F("  Listo."));
}

// de 30 a 40 fps, de 2 en 2: si el motor se traba o chilla, ahí está su tope sin carga
void margen() {
  Serial.println(F("  Margen: de 30 a 40 fps de 2 en 2. Cualquier tecla para parar."));
  for (int fps = 30; fps <= 40 && !Serial.available(); fps += 2) {
    prueba(fps, VUELTAS);
    delay(800);
  }
  Serial.println(F("  Listo. Si en alguna se trabo, el tope esta debajo de esa."));
}

// gira sin parar a una velocidad hasta que llega algo por el monitor serie, y frena con la rampa.
// Sirve para escuchar el motor: zumbidos, vibración o golpes a cierta velocidad.
void continuo(float fps) {
  fps = acotar(fps);
  float hz = hzDe(fps);
  Serial.print(F("  Girando a "));
  Serial.print(fps, 0);
  Serial.print(F(" fps ("));
  Serial.print(rpmDe(fps), 0);
  Serial.println(F(" rpm). Cualquier tecla frena."));
  sentido(true);
  digitalWrite(LED_BUILTIN, HIGH);
  float f = F0;
  bool frenando = false;
  unsigned long periodo = (unsigned long)(1000000.0 / F0);
  unsigned long t = micros(), tAnt = t, tReporte = millis() + 2000;
  long pulsosReporte = 0;
  unsigned long tInicioReporte = micros();
  for (long k = 0;; k++) {
    pulso();
    pulsosReporte++;
    if (!frenando && Serial.available()) {
      frenando = true;
      tAnt = micros();
    }
    // como en mover(): las cuentas, solo en las rampas y cada 16 pulsos
    if ((frenando || f < hz) && (k & 15) == 0) {
      unsigned long ahora = micros();
      float dt = (ahora - tAnt) / 1000000.0;
      tAnt = ahora;
      if (frenando) {
        f -= ACEL * dt;
        if (f <= F0) break;
      } else {
        f += ACEL * dt;
        if (f > hz) f = hz;
      }
      periodo = (unsigned long)(1000000.0 / f);
    }
    t += periodo;
    if ((long)(t - micros()) <= 0) t = micros();
    else while ((long)(t - micros()) > 0) {}
    if (!frenando && (long)(millis() - tReporte) >= 0) {  // cada 2 s, lo medido
      unsigned long ahora = micros();
      float medido = pulsosReporte * 1000000.0 / (ahora - tInicioReporte) * CUADROS_POR_VUELTA / PULSOS_POR_VUELTA;
      Serial.print(F("    medido "));
      Serial.print(medido, 2);
      Serial.println(F(" fps"));
      pulsosReporte = 0;
      tInicioReporte = micros();
      t = tInicioReporte;
      tReporte = millis() + 2000;
    }
  }
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println(F("  Detenido."));
}

void ayuda() {
  Serial.println();
  Serial.println(F("Praxiboscopic - velocidades de la obra con un motor"));
  Serial.println(F("  LED L: destello cada segundo = en espera; fijo = girando"));
  Serial.println(F("  6 fps = 40 rpm, 15 = 100, 24 = 160, 30 = 200 (el tope de la obra)"));
  Serial.println(F("  ?            esta lista"));
  Serial.println(F("  s            las cuatro velocidades: 6, 15, 24 y 30 fps, ida y regreso"));
  Serial.println(F("  f fps [n]    una velocidad, n vueltas de ida y de regreso (24 fps y 3 vueltas si no dices)"));
  Serial.println(F("  c fps        girar sin parar a esa velocidad; cualquier tecla frena"));
  Serial.println(F("  m            margen: de 30 a 40 fps de 2 en 2"));
  Serial.println(F("  r            volver a repetir las cuatro velocidades solas"));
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
  Serial.println(F("En 3 s empiezan las cuatro velocidades, y se repiten solas. Escribe algo para detenerlas."));
  siguiente = millis() + 3000;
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
    String resto = s.substring(1);
    resto.trim();
    int esp = resto.indexOf(' ');
    float a = resto.toFloat();
    int b = esp > 0 ? resto.substring(esp + 1).toInt() : 0;
    Serial.print(F("> "));
    Serial.println(s);
    switch (c) {
      case '?': ayuda(); break;
      case 's': secuencia(); break;
      case 'f': prueba(a, b); break;
      case 'c': continuo(a); break;
      case 'm': margen(); break;
      case 'r':
        repitiendo = true;
        siguiente = millis() + 1000;
        Serial.println(F("  Las cuatro velocidades se repiten solas otra vez."));
        break;
      default: Serial.println(F("  No conozco ese comando. Escribe ? para ver la lista.")); break;
    }
    while (Serial.available()) Serial.read();
    return;
  }

  if (repitiendo && (long)(millis() - siguiente) >= 0) {
    secuencia();
    siguiente = millis() + ESPERA_MS;
  }
}
