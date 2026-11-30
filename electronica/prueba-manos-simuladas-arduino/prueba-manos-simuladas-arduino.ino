// Praxiboscopic · los dos motores con manos simuladas: para ver si cada tambor gira hacia donde debe.
//
// Es prueba-tambores-arduino sin sensores: un guion hace de manos y los motores se mueven como lo hará la obra, cada
// uno a la velocidad real de su tambor, con la película de 5 s simulada (ADR-0011). Mismos pines: no se reconecta
// nada, y los sensores pueden quedarse puestos (no se leen). No usa bibliotecas.
//
// Hacia dónde deben girar. Mira la mesa desde arriba, con la ventana al frente: el tambor 1 queda a la izquierda y el
// 2 a la derecha. La película sale por el lado de afuera de cada tambor, así que los dos giran en el mismo sentido,
// como un casete:
//   mano 1 → la película va hacia el tambor 1 → los dos giran en sentido HORARIO (como las manecillas del reloj)
//   mano 2 → la película va hacia el tambor 2 → los dos giran en sentido ANTIHORARIO
// Los motores van parados con el eje hacia arriba, así que giran igual que su tambor. Un motor suelto en la mesa se
// mira desde la punta del eje.
//
// Si un motor gira al revés: con la fuente desenchufada, intercambia en su driver los dos cables de UNA misma bobina
// (el de A+ con el de A−). Así queda bien para todos los programas. Nunca cruces un cable de A con uno de B: así el
// motor vibra en vez de girar. (También se puede cambiar su HIGH por LOW en DIR_HACIA_1, pero solo vale aquí.)
// Si los dos giran al revés, cambia los dos.
//
// El guion empieza a los 3 s y se repite. La película simulada empieza en el cuadro 1, toda en el tambor 2:
//   mano 1 a 35 cm (6 fps), 3 s     → horario; al quitarla frena y queda en un cuadro
//   mano 2 a 35 cm, 3 s             → antihorario
//   mano 1 a 15 cm (24 fps), 3 s    → horario, más rápido
//   mano 2 a 15 cm, 3 s             → antihorario
//   mano 1 a 3 cm (30 fps)          → horario hasta el cuadro 120: frena sola antes del final
//   mano 2 a 3 cm                   → antihorario hasta el cuadro 1
//   mano 1 a 25 cm (15 fps) y, 1 s después, también la 2 → manda la 1, que llegó primero: sigue horario
//   mano 2 a 15 cm                  → regresa al cuadro 1 para empezar otra vez
// Lo que escribas en el monitor serie detiene el guion: se quitan las manos y la película se detiene en un cuadro.
//
// Conexión (la de prueba-tambores-arduino; en el Mega, lo del 10 va al 12 y lo del 9 al 11)
//   Driver 1 (motor del tambor 1):  10 → PUL+    3 → DIR+    GND → PUL− y DIR−
//   Driver 2 (motor del tambor 2):   9 → PUL+    5 → DIR+    GND → PUL− y DIR−
// Sin brazo tensor los motores siguen el modelo sin corrección: pruébalo sin película.
//
// El LED «L» de la placa:
//   destello corto cada segundo → en espera
//   encendido fijo              → algún motor está girando
//
// Monitor serie a 115200 baudios, con fin de línea «Nueva línea». Comandos:
//   ?            esta lista
//   1 cm [s]     la mano 1 a esa distancia (35 cm si no dices) durante s segundos (3 si no dices)
//   2 cm [s]     lo mismo con la mano 2
//   i            la película simulada vuelve al cuadro 1 sin mover los motores; u, al cuadro 120
//   r            volver a repetir el guion solo

#include <stdlib.h>

// ---------- pines ----------

#if defined(__AVR_ATmega2560__) || defined(__AVR_ATmega1280__)
const uint8_t PIN_PUL[2] = { 12, 11 };  // OC1B y OC1A del Mega
#elif defined(__AVR_ATmega328P__) || defined(__AVR_ATmega168__)
const uint8_t PIN_PUL[2] = { 10, 9 };   // OC1B y OC1A del Uno y del Nano
#else
#error "Este programa usa el Timer1 de un Arduino Uno, Nano o Mega"
#endif
const uint8_t PIN_DIR[2] = { 3, 5 };


// Nivel de DIR con el que cada motor lleva la película hacia el tambor 1 (el mismo de prueba-tambores-arduino). Si un
// motor gira al revés, mejor intercambia A+ con A− en su driver (arriba); cambiarlo aquí solo vale en este programa.
const uint8_t DIR_HACIA_1[2] = { HIGH, HIGH };

// ---------- la obra (ADR-0011, con los números del modelo para la película de 5 s) ----------

const float PASO = 36;                         // mm por cuadro
const int CUADROS = 120;
const float RECORRIDO = (CUADROS - 1) * PASO;  // 4284 mm del cuadro 1 al 120
const float T_MM = 0.217;                      // grosor de la película laminada
const float R0 = 51.566;                       // radio del núcleo (Ø103,1 mm)
const float ON1_0 = 370.79;                    // película en el tambor 1 con el cuadro 1 en la ventana (mm)
const float ON2_0 = 4653.26;                   // y en el tambor 2
const float ACEL = 2000;                       // mm/s²
const float PULSOS_POR_VUELTA = 3200;          // DM542: SW5 ON, SW6 ON, SW7 OFF, SW8 ON
const float PULSOS_POR_MM_RADIO = PULSOS_POR_VUELTA / T_MM;  // giro del tambor por cada mm que crece su radio

const int TABLA_MM[] = { 350, 250, 150, 30 };
const float TABLA_FPS[] = { 6, 15, 24, 30 };

// ---------- seguimiento de los motores ----------

const float KP = 30;            // 1/s: corrige la diferencia entre los pulsos dados y los que pide el modelo
const float CORR_MAX = 1000;    // pulsos/s
const float F_MIN = 50;         // por debajo, el motor se detiene...
const float F_FIN = 200;        // ...o da sus últimos pulsos a este ritmo
const float F_MAX = 13000;

// ---------- los pulsos: Timer1 libre a 2 MHz, un canal por motor en modo «toggle» ----------
// Cada comparación invierte el pin por sí sola y la interrupción solo programa el siguiente cambio: el pulso sale
// exacto aunque el programa esté ocupado leyendo un sensor. Motor 1 = canal B (OCR1B), motor 2 = canal A (OCR1A).

struct Canal {
  volatile long pos;        // pulsos dados; + lleva la película hacia el tambor 1
  volatile int8_t dir;      // +1 o −1
  volatile uint16_t medio;  // medio periodo, en ticks de 0,5 µs...
  volatile uint8_t frac;    // ...y su fracción en 1/256 de tick
  volatile uint8_t acum;
  volatile bool alto;       // el pin está en alto
  volatile bool parar;      // detenerse al terminar el pulso en curso
  volatile bool corriendo;
};
Canal canal[2];

#define CANAL_ISR(VECT, I, OCR, COMBITS, OCIE)  \
  ISR(VECT) {                                   \
    Canal &c = canal[I];                        \
    c.alto = !c.alto;                           \
    if (!c.alto) {                              \
      c.pos += c.dir;                           \
      if (c.parar) {                            \
        TCCR1A &= ~(COMBITS);                   \
        TIMSK1 &= ~_BV(OCIE);                   \
        c.corriendo = false;                    \
        c.parar = false;                        \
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

void arrancarCanal(uint8_t i, int8_t dir, float hz) {
  digitalWrite(PIN_DIR[i], dir > 0 ? DIR_HACIA_1[i] : !DIR_HACIA_1[i]);
  delayMicroseconds(10);  // el DM542 pide 5 µs entre DIR y el primer pulso
  fijarHz(i, hz);
  noInterrupts();
  Canal &c = canal[i];
  c.dir = dir;
  c.alto = false;
  c.parar = false;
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

// Con el pin en bajo se suelta de inmediato; en alto, al terminar ese pulso.
void pararCanal(uint8_t i) {
  noInterrupts();
  Canal &c = canal[i];
  if (c.corriendo) {
    if (!c.alto) {
      if (i == 0) {
        TCCR1A &= ~(_BV(COM1B1) | _BV(COM1B0));
        TIMSK1 &= ~_BV(OCIE1B);
      } else {
        TCCR1A &= ~(_BV(COM1A1) | _BV(COM1A0));
        TIMSK1 &= ~_BV(OCIE1A);
      }
      c.corriendo = false;
      c.parar = false;
    } else {
      c.parar = true;
    }
  }
  interrupts();
}

// ---------- la película simulada ----------

float s = 0;        // mm desde el cuadro 1; crece hacia el tambor 1
float v = 0;        // mm/s; + hacia el tambor 1
float sParo = -1;   // cuadro donde se detiene (mm), −1 si va con mano
int8_t dueno = 0;   // 0 nadie, 1 o 2: la mano que manda
float R1_0, R2_0;
float rpmMotor[2] = { 0, 0 };

float radio(float on) { return sqrt(R0 * R0 + on * T_MM / PI); }

float fpsDe(float mm) {
  if (mm <= TABLA_MM[3]) return TABLA_FPS[3];
  if (mm >= TABLA_MM[0]) return TABLA_FPS[0];
  for (int i = 0; i < 3; i++) {
    if (mm <= TABLA_MM[i] && mm >= TABLA_MM[i + 1]) {
      float t = (TABLA_MM[i] - mm) / (float)(TABLA_MM[i] - TABLA_MM[i + 1]);
      return TABLA_FPS[i] + t * (TABLA_FPS[i + 1] - TABLA_FPS[i]);
    }
  }
  return 0;
}

// el primer cuadro en el sentido de la marcha que deja frenar a 2 m/s²
float paroDesde(float x, float vel) {
  if (fabs(vel) < 0.001) return round(x / PASO) * PASO;
  float d = vel * vel / (2 * ACEL);
  if (vel > 0) {
    float k = ceil((x + d - 0.001) / PASO);
    return min(k * PASO, RECORRIDO);
  }
  float k = floor((x - d + 0.001) / PASO);
  return max(k * PASO, (float)0);
}

// un paso del programa de la propuesta (src/mech/reels.ts, ReelController.step), con una sola película
void pasoPelicula(float fpsMano1, float fpsMano2, float dt) {
  float vT;
  if (dueno) {
    vT = dueno == 1 ? fpsMano1 * PASO : -fpsMano2 * PASO;
    sParo = -1;
    // frena antes de los extremos para quedar con el primer o el último cuadro centrado
    if (vT > 0) vT = min(vT, (float)sqrt(2 * ACEL * max(RECORRIDO - s - max(v, (float)0) * dt, (float)0)));
    else vT = max(vT, -(float)sqrt(2 * ACEL * max(s + min(v, (float)0) * dt, (float)0)));
  } else {
    if (sParo < 0) sParo = paroDesde(s, v);
    float d = sParo - s;
    // con la distancia que quedará después de este paso: sin eso la película llega con velocidad, se pasa del
    // cuadro hasta 2 mm y regresa, y el motor da un tirón hacia atrás al detenerse
    float dl = fabs(d) - max((d >= 0 ? v : -v), (float)0) * dt;
    vT = (d >= 0 ? 1 : -1) * sqrt(2 * ACEL * max(dl, (float)0));
  }
  float v0 = v;
  float v1 = v0 + constrain(vT - v0, -ACEL * dt, ACEL * dt);
  float s1 = s + 0.5 * (v0 + v1) * dt;
  if (s1 >= RECORRIDO) {
    s1 = RECORRIDO;
    if (v1 > 0) v1 = 0;
  }
  if (s1 <= 0) {
    s1 = 0;
    if (v1 < 0) v1 = 0;
  }
  if (sParo >= 0 && fabs(sParo - s1) < 0.02 && fabs(v1) < 1.5 * ACEL * dt) {
    s1 = sParo;
    v1 = 0;
  }
  s = s1;
  v = v1;
}

// Cada motor sigue al modelo: los pulsos que debería llevar su tambor para esta posición de la película, a la
// velocidad que le toca por su radio, más una corrección pequeña por lo que se haya adelantado o atrasado.
void seguir(uint8_t i) {
  float r, q;
  if (i == 0) {
    r = radio(ON1_0 + s);
    q = (r - R1_0) * PULSOS_POR_MM_RADIO;  // el tambor 1 enrolla
  } else {
    r = radio(ON2_0 - s);
    q = (R2_0 - r) * PULSOS_POR_MM_RADIO;  // el tambor 2 suelta
  }
  long p;
  bool corre;
  int8_t dir;
  noInterrupts();
  p = canal[i].pos;
  corre = canal[i].corriendo;
  dir = canal[i].dir;
  interrupts();
  float ff = v * PULSOS_POR_VUELTA / (2 * PI * r);
  rpmMotor[i] = ff * 60 / PULSOS_POR_VUELTA;
  float e = q - p;
  float f = ff + constrain(KP * e, -CORR_MAX, CORR_MAX);
  float af = fabs(f);
  int8_t quiere = 0;
  if (af >= F_MIN) {
    quiere = f > 0 ? 1 : -1;
  } else if (fabs(e) >= 0.5) {  // ya casi: los últimos pulsos hasta quedar exacto
    quiere = e > 0 ? 1 : -1;
    af = F_FIN;
  }
  if (corre) {
    if (quiere != dir) {
      pararCanal(i);  // para cambiar de sentido o quedarse: arranca de nuevo en el siguiente paso si hace falta
    } else {
      noInterrupts();
      canal[i].parar = false;
      interrupts();
      fijarHz(i, af);
    }
  } else if (quiere != 0) {
    arrancarCanal(i, quiere, af);
  }
}

bool enMarcha() {
  return v != 0 || canal[0].corriendo || canal[1].corriendo;
}

// ---------- las manos simuladas ----------

int mmMano[2] = { 0, 0 };              // distancia de cada mano (mm); 0: no está
unsigned long desdeMano[2] = { 0, 0 };  // cuándo llegó
unsigned long finMano[2] = { 0, 0 };    // las de los comandos 1 y 2 se quitan solas (0: no)

void ponerMano(uint8_t i, int mm) {
  if (mm > 0 && mmMano[i] == 0) desdeMano[i] = millis();
  mmMano[i] = mm;
  if (mm == 0) finMano[i] = 0;
}

float fpsMano(uint8_t i) { return mmMano[i] > 0 ? fpsDe(mmMano[i]) : 0; }

void esperado(uint8_t mano) {
  if (mano == 1) Serial.println(F("    debe verse: pelicula hacia el tambor 1; los dos ejes giran HORARIO vistos desde arriba"));
  else Serial.println(F("    debe verse: pelicula hacia el tambor 2; los dos ejes giran ANTIHORARIO vistos desde arriba"));
}

// ---------- el guion ----------
// Cada paso pone las manos, dice qué debe pasar y devuelve cuánto dura: milisegundos, QUIETA (hasta que todo se
// detenga, más 1,5 s) o HASTA_FINAL (hasta que la película se detenga en un extremo con la mano puesta).

const long QUIETA = -1, HASTA_FINAL = -2, FIN = -3;
int8_t pasoGuion = -1;  // −1: sin guion
unsigned long tPaso = 0, tQuieta = 0, siguienteGuion = 0;
long durPaso = 0;
bool guionSolo = true;

long quitar() {
  ponerMano(0, 0);
  ponerMano(1, 0);
  Serial.println(F("Sin manos: frena y queda en un cuadro"));
  return QUIETA;
}

long guion(int8_t k) {
  switch (k) {
    case 0:
      ponerMano(0, 350);
      Serial.println(F("Mano 1 a 35 cm: 6 fps durante 3 s"));
      esperado(1);
      return 3000;
    case 1: return quitar();
    case 2:
      ponerMano(1, 350);
      Serial.println(F("Mano 2 a 35 cm: 6 fps durante 3 s"));
      esperado(2);
      return 3000;
    case 3: return quitar();
    case 4:
      ponerMano(0, 150);
      Serial.println(F("Mano 1 a 15 cm: 24 fps durante 3 s"));
      esperado(1);
      return 3000;
    case 5: return quitar();
    case 6:
      ponerMano(1, 150);
      Serial.println(F("Mano 2 a 15 cm: 24 fps durante 3 s"));
      esperado(2);
      return 3000;
    case 7: return quitar();
    case 8:
      ponerMano(0, 30);
      Serial.println(F("Mano 1 a 3 cm: 30 fps hasta el cuadro 120; frena sola antes del final"));
      esperado(1);
      return HASTA_FINAL;
    case 9:
      ponerMano(0, 0);
      ponerMano(1, 30);
      Serial.println(F("Mano 2 a 3 cm: 30 fps hasta el cuadro 1"));
      esperado(2);
      return HASTA_FINAL;
    case 10: return quitar();
    case 11:
      ponerMano(0, 250);
      Serial.println(F("Mano 1 a 25 cm: 15 fps..."));
      esperado(1);
      return 1000;
    case 12:
      ponerMano(1, 150);
      Serial.println(F("...y llega la mano 2 a 15 cm: manda la 1, que llego primero. No cambia nada."));
      return 1500;
    case 13:
      ponerMano(1, 0);
      return 500;
    case 14: return quitar();
    case 15:
      ponerMano(1, 150);
      Serial.println(F("Mano 2 a 15 cm: regresa al cuadro 1 para empezar otra vez"));
      esperado(2);
      return HASTA_FINAL;
    case 16: return quitar();
    default: return FIN;
  }
}

void empezarGuion() {
  Serial.println(F("--- Guion de manos simuladas"));
  pasoGuion = 0;
  tPaso = tQuieta = millis();
  durPaso = guion(0);
}

void avanzarGuion() {
  if (pasoGuion < 0) return;
  unsigned long ahora = millis();
  long t = (long)(ahora - tPaso);
  bool listo;
  if (durPaso >= 0) {
    listo = t >= durPaso;
  } else if (durPaso == QUIETA) {
    if (enMarcha()) tQuieta = ahora;
    listo = (long)(ahora - tQuieta) >= 1500;
  } else {
    listo = t >= 300 && !enMarcha();  // HASTA_FINAL: ya arrancó y se detuvo en el extremo
  }
  if (!listo) return;
  pasoGuion++;
  tPaso = tQuieta = ahora;
  durPaso = guion(pasoGuion);
  if (durPaso == FIN) {
    pasoGuion = -1;
    siguienteGuion = ahora + 5000;
    Serial.println(F("--- Fin del guion. Se repite en 5 s; escribe algo para detenerlo."));
  }
}

// ---------- reporte ----------

bool reportando = false;
int8_t duenoAntes = 0;
bool avisoFinal = false;

int cuadro() { return (int)round(s / PASO) + 1; }

void reportar() {
  if (!enMarcha()) {
    if (reportando) {
      Serial.print(F("  Quieta en el cuadro "));
      Serial.println(cuadro());
      reportando = false;
    }
    return;
  }
  reportando = true;
  Serial.print(F("  cuadro "));
  Serial.print(cuadro());
  Serial.print(F(" | "));
  Serial.print(fabs(v) / PASO, 1);
  Serial.print(v > 0 ? F(" fps hacia el tambor 1") : v < 0 ? F(" fps hacia el tambor 2") : F(" fps"));
  Serial.print(F(" | motor 1 "));
  Serial.print(fabs(rpmMotor[0]), 1);
  Serial.print(F(" rpm, motor 2 "));
  Serial.print(fabs(rpmMotor[1]), 1);
  Serial.print(F(" rpm"));
  if (v > 0) Serial.print(F(", los dos HORARIO"));
  else if (v < 0) Serial.print(F(", los dos ANTIHORARIO"));
  Serial.println();
}

void eventos() {
  if (dueno != duenoAntes) {
    if (dueno) {
      Serial.print(F("  Manda la mano "));
      Serial.println(dueno);
    }
    duenoAntes = dueno;
    avisoFinal = false;
  }
  if (dueno && v == 0 && !avisoFinal) {
    if (dueno == 1 && s >= RECORRIDO) {
      Serial.println(F("  Ultimo cuadro: toda la pelicula esta en el tambor 1."));
      avisoFinal = true;
    } else if (dueno == 2 && s <= 0) {
      Serial.println(F("  Primer cuadro: toda la pelicula esta en el tambor 2."));
      avisoFinal = true;
    }
  }
}

// ---------- comandos ----------

void ayuda() {
  Serial.println();
  Serial.println(F("Praxiboscopic - los dos motores con manos simuladas (pines de prueba-tambores)"));
  Serial.println(F("  Vistos desde arriba, con la ventana al frente (tambor 1 a la izquierda):"));
  Serial.println(F("  mano 1 -> pelicula hacia el tambor 1 -> los dos ejes HORARIO"));
  Serial.println(F("  mano 2 -> pelicula hacia el tambor 2 -> los dos ejes ANTIHORARIO"));
  Serial.println(F("  35 cm -> 6 fps, 25 -> 15, 15 -> 24, 3 cm -> 30 fps"));
  Serial.println(F("  LED L: destello cada segundo = en espera; fijo = girando"));
  Serial.println(F("  ?          esta lista"));
  Serial.println(F("  1 cm [s]   la mano 1 a esa distancia (35 cm y 3 s si no dices)"));
  Serial.println(F("  2 cm [s]   lo mismo con la mano 2"));
  Serial.println(F("  i          la pelicula simulada vuelve al cuadro 1; u, al cuadro 120 (sin mover motores)"));
  Serial.println(F("  r          volver a repetir el guion solo"));
  Serial.println();
}

// pone la película simulada en un cuadro sin mover los motores
void ponerEn(float x) {
  s = x;
  v = 0;
  sParo = -1;
  float q1 = (radio(ON1_0 + s) - R1_0) * PULSOS_POR_MM_RADIO;
  float q2 = (R2_0 - radio(ON2_0 - s)) * PULSOS_POR_MM_RADIO;
  noInterrupts();
  canal[0].pos = (long)round(q1);
  canal[1].pos = (long)round(q2);
  interrupts();
  Serial.print(F("  La pelicula simulada esta en el cuadro "));
  Serial.println(cuadro());
}

void comando(char *p) {
  while (*p == ' ') p++;
  if (!*p) return;
  Serial.print(F("> "));
  Serial.println(p);
  if (pasoGuion >= 0 || guionSolo) {
    pasoGuion = -1;
    guionSolo = false;
    ponerMano(0, 0);
    ponerMano(1, 0);
    Serial.println(F("  Guion detenido. Escribe r para reanudarlo."));
  }
  char c = *p++;
  float a = strtod(p, &p);
  long b = strtol(p, NULL, 10);
  switch (c) {
    case '?': ayuda(); break;
    case '1':
    case '2': {
      uint8_t i = c - '1';
      if (a <= 0) a = 35;
      if (a > 35) {
        Serial.println(F("  La mano toma la pelicula a 35 cm o menos."));
        break;
      }
      if (a < 1) a = 1;
      if (b <= 0) b = 3;
      if (b > 60) b = 60;
      ponerMano(i, (int)(a * 10));
      finMano[i] = millis() + b * 1000;
      if (finMano[i] == 0) finMano[i] = 1;
      Serial.print(F("  Mano "));
      Serial.print(i + 1);
      Serial.print(F(" a "));
      Serial.print(a, 0);
      Serial.print(F(" cm ("));
      Serial.print(fpsDe(a * 10), 1);
      Serial.print(F(" fps) durante "));
      Serial.print(b);
      Serial.println(F(" s"));
      if (mmMano[1 - i] && dueno == 2 - i) {
        Serial.print(F("    la mano "));
        Serial.print(2 - i);
        Serial.println(F(" llego primero y sigue mandando; esta manda cuando se quite aquella"));
      } else {
        esperado(i + 1);
      }
      break;
    }
    case 'i':
    case 'u':
      if (enMarcha() || mmMano[0] || mmMano[1]) Serial.println(F("  Espera a que todo se detenga."));
      else ponerEn(c == 'i' ? 0 : RECORRIDO);
      break;
    case 'r':
      guionSolo = true;
      siguienteGuion = millis() + 1000;
      Serial.println(F("  El guion se repite solo otra vez."));
      break;
    default: Serial.println(F("  No conozco ese comando. Escribe ? para ver la lista.")); break;
  }
}

// las líneas del monitor serie se juntan sin detener el programa
char linea[24];
uint8_t nLinea = 0;
unsigned long tCaracter = 0;

void leerSerie() {
  while (Serial.available()) {
    char c = Serial.read();
    tCaracter = millis();
    if (c == '\n' || c == '\r') {
      if (nLinea) {
        linea[nLinea] = 0;
        nLinea = 0;
        comando(linea);
      }
      continue;
    }
    if (nLinea < sizeof(linea) - 1) linea[nLinea++] = c;
  }
  if (nLinea && (long)(millis() - tCaracter) > 200) {  // sin fin de línea: vale igual
    linea[nLinea] = 0;
    nLinea = 0;
    comando(linea);
  }
}

// ---------- arranque y ciclo ----------

unsigned long tControl = 0, tReporte = 0;

void setup() {
  for (uint8_t i = 0; i < 2; i++) {
    digitalWrite(PIN_PUL[i], LOW);
    pinMode(PIN_PUL[i], OUTPUT);
    pinMode(PIN_DIR[i], OUTPUT);
    digitalWrite(PIN_DIR[i], DIR_HACIA_1[i]);
  }
  pinMode(LED_BUILTIN, OUTPUT);
  // Timer1 corriendo libre a 2 MHz (16 MHz / 8), sin PWM: lo usan los dos canales de pulsos
  noInterrupts();
  TCCR1A = 0;
  TCCR1B = _BV(CS11);
  TIMSK1 = 0;
  interrupts();
  R1_0 = radio(ON1_0);
  R2_0 = radio(ON2_0);
  Serial.begin(115200);
  delay(300);
  ayuda();
  Serial.println(F("La pelicula simulada esta en el cuadro 1, toda en el tambor 2. El guion empieza en 3 s."));
  siguienteGuion = millis() + 3000;
  tControl = micros();
  tReporte = millis();
}

void loop() {
  unsigned long ahora = millis();

  if (guionSolo && pasoGuion < 0 && (long)(ahora - siguienteGuion) >= 0 && !enMarcha()) empezarGuion();
  avanzarGuion();
  for (uint8_t i = 0; i < 2; i++)
    if (finMano[i] && (long)(ahora - finMano[i]) >= 0) {
      ponerMano(i, 0);
      Serial.println(F("  Mano quitada: frena y queda en un cuadro"));
    }

  // quién manda: la primera mano que llegó, mientras siga ahí
  bool a1 = mmMano[0] > 0, a2 = mmMano[1] > 0;
  if (a1 && a2) {
    if (dueno == 0) dueno = (long)(desdeMano[0] - desdeMano[1]) <= 0 ? 1 : 2;
  } else dueno = a1 ? 1 : a2 ? 2 : 0;

  // la película y los motores, cada 2 ms
  unsigned long us = micros();
  if (us - tControl >= 2000) {
    float dt = (us - tControl) / 1000000.0;
    tControl = us;
    if (dt > 0.02) dt = 0.02;
    pasoPelicula(fpsMano(0), fpsMano(1), dt);
    seguir(0);
    seguir(1);
  }

  eventos();
  if ((long)(ahora - tReporte) >= 500) {
    tReporte = ahora;
    reportar();
  }

  if (enMarcha()) digitalWrite(LED_BUILTIN, HIGH);
  else digitalWrite(LED_BUILTIN, ahora % 1000 < 40 ? HIGH : LOW);

  leerSerie();
}
