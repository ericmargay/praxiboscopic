// Praxiboscopic · la mesa de dos tambores en banco: dos motores, dos sensores de mano y las velocidades reales.
//
// Hace lo que hará la obra con la película de 5 s (ADR-0011), salvo el destello y el brazo tensor:
//   - la mano sobre el sensor 1 lleva la película hacia el tambor 1; sobre el sensor 2, hacia el tambor 2
//   - más rápido entre más cerca: 35 cm → 6 fps, 25 → 15, 15 → 24, 3 cm o menos → 30 fps (se interpola entre puntos)
//   - cada motor gira a la velocidad real de su tambor: el que tiene más película (radio mayor) gira más despacio.
//     A 24 fps van de 151 a 160 rpm según cuánta película tenga cada uno, y nunca giran igual salvo a la mitad.
//   - acelera y frena a 2 m/s²; frena antes del final para dejar el primer o el último cuadro centrado, y ahí espera
//     a la otra mano
//   - sin mano, se detiene en un cuadro; con las dos manos, manda la primera que llegó
// La película es simulada: el programa sabe dónde estaría (cuadro 1 a 120) por los pulsos que ha mandado. Al encender
// supone que está toda en el tambor 2, con el cuadro 1 en la ventana.
//
// Sin brazo tensor (AS5600) los motores siguen el modelo sin corrección: pruébalo sin película, o con película mirando
// que no se afloje ni se tense de más.
//
// Bibliotecas: «VL53L4CD» de Pololu (Herramientas → Administrar bibliotecas). Nada más.
//
// Conexión (Arduino Uno o Nano; en el Mega, lo del 10 va al 12, lo del 9 al 11, SDA al 20 y SCL al 21)
//   Driver 1 (motor del tambor 1):  10 → PUL+    3 → DIR+    GND → PUL− y DIR−
//   Driver 2 (motor del tambor 2):   9 → PUL+    5 → DIR+    GND → PUL− y DIR−
//   Sensores SparkFun VL53L4CD, los dos en paralelo (o encadenados con su cable Qwiic):
//     3.3V → 3V3 de los dos (¡no al 5V!)   GND → GND   A4 → SDA   A5 → SCL
//     4 → SHUT del sensor 2 (el pin 6 de su tira: GND, 3V3, SDA, SCL, INT, SHUT). El sensor 1 no lleva SHUT.
//   El sensor 1 va sobre el tambor 1 y el sensor 2 sobre el tambor 2, mirando hacia arriba, sin nada encima.
// Los pulsos los hace el Timer1 del Arduino (pines 9 y 10): leer los sensores no le quita ritmo a los motores.
//
// Al arrancar calibra 3 s: no pongas las manos. Si un sensor ve algo sin mano (un reflejo, un cable, la tapa), lo
// anota y después lo ignora.
//
// Correcciones de la mano respecto a prueba-mano-vl53l4cd (con los SparkFun se movía solo y hacía cosas raras
// pasando los 35 cm):
//   - una lectura solo vale si el sensor está seguro: sigma de 15 mm o menos (de fábrica acepta hasta 40 mm)
//   - mediana de las tres últimas lecturas: un salto suelto no cuenta
//   - para tomar la película la mano tiene que estar a 35 cm o menos durante 150 ms y en al menos 5 lecturas
//   - ya tomada, la suelta hasta pasar de 40 cm (histéresis): de 35 a 40 cm sigue a 6 fps, sin arrancar y frenar
//   - una lectura perdida no suelta la película: hacen falta 100 ms sin ver la mano
//
// El LED «L» de la placa:
//   destello corto cada segundo → en espera
//   encendido fijo              → algún motor está girando
//   parpadeo rápido             → un sensor no responde
//
// Monitor serie a 115200 baudios, con fin de línea «Nueva línea». Comandos (con todo quieto):
//   ?   esta lista
//   1   el motor 1 da una vuelta hacia el tambor 1 y regresa (para revisar el sentido); 2, lo mismo con el motor 2
//   i   la película simulada vuelve al cuadro 1 (toda en el tambor 2) sin mover los motores
//   u   la película simulada pasa al cuadro 120 (toda en el tambor 1) sin mover los motores
//   c   calibrar otra vez, sin manos
//   e   estadística: con la mano quieta, 3 s de lecturas de cada sensor
//   v   ver cada lectura de los sensores (estado, distancia, sigma y señal); otra v lo quita
//   g   números para el Serial Plotter; otra g los quita

#include <Wire.h>
#include <VL53L4CD.h>

// tipos: van antes que todo porque el IDE de Arduino declara las funciones al principio del archivo

struct Lectura {
  int mm;
  uint8_t estado;
  uint16_t sigma;
  uint16_t senal;
};

// lo que cada sensor ve sin mano (calibración): se ignora salvo que la señal sea mucho más fuerte
struct Reflejo {
  bool hay;
  int dMax;
  uint16_t senalMax;
};

struct Mano {
  float filtrada;          // −1: no hay mano
  bool presente;           // ya pasó la espera: puede mandar
  unsigned long desde;     // cuándo empezó a verse
  unsigned long vista;     // última lectura dentro del alcance
  unsigned long tLect;     // última lectura, para el filtro
  uint8_t cuenta;          // lecturas dentro del alcance desde que empezó a verse
  int med[3];
  uint8_t nmed;
  int ultima;              // última lectura válida, para mostrarla (−1: nada)
};

// ---------- pines ----------

#if defined(__AVR_ATmega2560__) || defined(__AVR_ATmega1280__)
const uint8_t PIN_PUL[2] = { 12, 11 };  // OC1B y OC1A del Mega
#elif defined(__AVR_ATmega328P__) || defined(__AVR_ATmega168__)
const uint8_t PIN_PUL[2] = { 10, 9 };   // OC1B y OC1A del Uno y del Nano
#else
#error "Este programa usa el Timer1 de un Arduino Uno, Nano o Mega"
#endif
const uint8_t PIN_DIR[2] = { 3, 5 };
const uint8_t PIN_SHUT2 = 4;

// Nivel de DIR con el que cada motor lleva la película hacia el tambor 1. Los dos tambores giran en el mismo
// sentido (como un casete), así que con los motores iguales y montados igual es el mismo. Si con «1» y «2» un motor
// gira al revés del otro, cambia su HIGH por LOW. Si con la película puesta la mano 1 la lleva hacia el tambor 2,
// cambia los dos.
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

// ---------- la mano ----------

const int ENTRADA_MM = 350;               // la mano toma la película a esta distancia o menos...
const int SALIDA_MM = 400;                // ...y la suelta al pasar de esta
const unsigned long ESPERA_MANO_MS = 150;
const uint8_t LECTURAS_ENTRADA = 5;
const unsigned long HUECO_ENTRADA_MS = 60;  // mientras espera, un hueco más largo la descarta
const unsigned long HUECO_SALIDA_MS = 100;  // ya tomada, la suelta tras este tiempo sin verla
const float FILTRO_MS = 60;
const uint16_t SIGMA_MAX = 15;            // mm: incertidumbre máxima de una lectura que sí cuenta
const uint8_t TIEMPO_LECTURA_MS = 20;     // 50 lecturas por segundo en cada sensor: menos ruido que con 10 ms
const uint8_t DIR_SENSOR_1 = 0x2A;        // el sensor 2 se queda en 0x29

// ---------- seguimiento de los motores ----------

const float KP = 30;            // 1/s: corrige la diferencia entre los pulsos dados y los que pide el modelo
const float CORR_MAX = 1000;    // pulsos/s
const float F_MIN = 50;         // por debajo, el motor se detiene...
const float F_FIN = 200;        // ...o da sus últimos pulsos a este ritmo
const float F_MAX = 13000;
const float JOG_HZ = 1067;      // 20 rpm para las vueltas de prueba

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
float ajuste[2] = { 0, 0 }, jogV[2] = { 0, 0 };  // vueltas de prueba
int8_t jogMotor = -1;
float jogMeta = 0;
unsigned long jogPausa = 0;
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
  q += ajuste[i];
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
  float f = ff + jogV[i] + constrain(KP * e, -CORR_MAX, CORR_MAX);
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

// las vueltas de prueba de los comandos 1 y 2: una vuelta hacia el tambor 1, una pausa y de regreso
void pasoJog(float dt) {
  if (jogMotor < 0) return;
  uint8_t i = jogMotor;
  jogV[i] = 0;
  if (jogPausa && millis() < jogPausa) return;
  jogPausa = 0;
  float paso = JOG_HZ * dt;
  float d = jogMeta - ajuste[i];
  if (fabs(d) <= paso) {
    ajuste[i] = jogMeta;
    if (jogMeta > 0) {
      jogMeta = 0;
      jogPausa = millis() + 500;
    } else {
      jogMotor = -1;
    }
  } else {
    ajuste[i] += d > 0 ? paso : -paso;
    jogV[i] = d > 0 ? JOG_HZ : -JOG_HZ;
  }
}

bool enMarcha() {
  return v != 0 || canal[0].corriendo || canal[1].corriendo || jogMotor >= 0;
}

// ---------- sensores ----------

VL53L4CD sensor[2];
bool sensoresOk = false;
unsigned long tSensor[2] = { 0, 0 };  // última lectura de cada sensor
int lecturasSeg[2] = { 0, 0 }, contLecturas[2] = { 0, 0 };

Reflejo reflejo[2];

bool responde(uint8_t dir) {
  Wire.beginTransmission(dir);
  return Wire.endTransmission() == 0;
}

bool leer(uint8_t i, Lectura &l) {
  if (!sensor[i].dataReady()) return false;
  l.mm = sensor[i].read(false);
  l.estado = sensor[i].ranging_data.range_status;
  l.sigma = sensor[i].ranging_data.sigma_mm;
  l.senal = sensor[i].ranging_data.signal_rate_kcps;
  return sensor[i].last_status == 0;
}

bool valida(uint8_t i, const Lectura &l) {
  if (l.estado != 0 || l.mm < 1 || l.mm > 1300 || l.sigma > SIGMA_MAX) return false;
  if (reflejo[i].hay && l.mm <= reflejo[i].dMax + 30 && l.senal <= 2UL * reflejo[i].senalMax) return false;
  return true;
}

// Los dos sensores nacen en 0x29. Con el 2 apagado por su SHUT, el 1 pasa a 0x2A; después se enciende el 2.
// El RESET del Arduino no apaga los sensores: el 1 puede seguir en 0x2A de la vez anterior.
bool iniciarSensores() {
  pinMode(PIN_SHUT2, OUTPUT);
  digitalWrite(PIN_SHUT2, LOW);
  delay(10);
  for (uint8_t i = 0; i < 2; i++) sensor[i].setTimeout(100);
  if (responde(0x29)) {
    if (sensor[0].getAddress() != 0x29) sensor[0].setAddress(0x29);  // nadie en 0x2A: solo cambia el número guardado
    if (!sensor[0].init()) {
      Serial.println(F("  El sensor 1 responde pero no arranca."));
      return false;
    }
    sensor[0].setAddress(DIR_SENSOR_1);
  } else {
    sensor[0].setAddress(DIR_SENSOR_1);  // nadie en 0x29: el sensor 1 ya tenía su dirección nueva
    if (!sensor[0].init()) {
      Serial.println(F("  El sensor 1 no responde: revisa su 3V3, GND, SDA y SCL."));
      return false;
    }
  }
  pinMode(PIN_SHUT2, INPUT);  // suelto: la resistencia de 10 kOhm de la placa lo sube a 3,3 V y el sensor 2 arranca
  delay(10);
  if (!sensor[1].init()) {
    Serial.println(F("  El sensor 2 no responde: revisa sus cables y que su SHUT vaya al pin 4."));
    Serial.println(F("  Si su SHUT no estaba conectado, conectalo y desconecta el USB un momento."));
    return false;
  }
  for (uint8_t i = 0; i < 2; i++) {
    sensor[i].setRangeTiming(TIEMPO_LECTURA_MS, 0);
    sensor[i].startContinuous();
    tSensor[i] = millis();
  }
  return true;
}

// ---------- la mano: filtro, espera, histéresis ----------

Mano mano[2];

int mediana(int a, int b, int c) { return max(min(a, b), min(max(a, b), c)); }

void olvidar(Mano &m) {
  m.filtrada = -1;
  m.presente = false;
  m.nmed = 0;
  m.cuenta = 0;
}

void manoLectura(Mano &m, bool ok, int mm, unsigned long ahora) {
  float dt = m.tLect ? (float)(ahora - m.tLect) : FILTRO_MS;
  m.tLect = ahora;
  m.ultima = ok ? mm : -1;
  int limite = m.presente ? SALIDA_MM : ENTRADA_MM;
  if (!ok || mm > limite) return;
  m.med[m.nmed % 3] = mm;
  if (m.nmed < 255) m.nmed++;
  int x = m.nmed >= 3 ? mediana(m.med[0], m.med[1], m.med[2]) : mm;
  if (m.filtrada < 0) {
    m.filtrada = x;
    m.desde = ahora;
    m.cuenta = 0;
  } else {
    m.filtrada += (x - m.filtrada) * (1 - exp(-dt / FILTRO_MS));
  }
  m.vista = ahora;
  if (m.cuenta < 255) m.cuenta++;
}

// Las restas de tiempo van con signo: una marca tomada después de «ahora» daría, sin signo, un número enorme, y una
// sola lectura parecería una mano de varios segundos.
void manoTiempo(Mano &m, unsigned long ahora) {
  if (m.filtrada < 0) return;
  long hueco = (long)(ahora - m.vista);
  long visto = (long)(ahora - m.desde);
  if (!m.presente) {
    if (hueco > (long)HUECO_ENTRADA_MS) olvidar(m);
    else if (visto >= (long)ESPERA_MANO_MS && m.cuenta >= LECTURAS_ENTRADA) m.presente = true;
  } else if (hueco > (long)HUECO_SALIDA_MS) {
    olvidar(m);
  }
}

float fpsMano(const Mano &m) { return m.presente ? fpsDe(m.filtrada) : 0; }

// ---------- calibración y estadística ----------

// Un reflejo es algo que el sensor ve una y otra vez sin mano, a la misma distancia (±20 mm). Una lectura suelta no
// cuenta: de esas se encargan la mediana y la espera.
const uint8_t CAL_MAX = 40;
void calibrar() {
  Serial.println(F("Calibrando 3 s: no acerques nada a los sensores..."));
  for (uint8_t i = 0; i < 2; i++) reflejo[i] = { false, 0, 0 };
  long n[2] = { 0, 0 };
  int dMin[2] = { 9999, 9999 };
  int cmm[2][CAL_MAX];
  uint16_t csen[2][CAL_MAX];
  uint8_t nc[2] = { 0, 0 };
  long vistos[2] = { 0, 0 };
  unsigned long fin = millis() + 3000;
  while ((long)(fin - millis()) > 0) {
    digitalWrite(LED_BUILTIN, millis() % 1000 < 40 ? HIGH : LOW);
    for (uint8_t i = 0; i < 2; i++) {
      Lectura l;
      if (!leer(i, l)) continue;
      n[i]++;
      tSensor[i] = millis();
      if (l.estado == 0 && l.mm >= 1 && l.mm <= SALIDA_MM + 50 && l.sigma <= SIGMA_MAX && nc[i] < CAL_MAX) {
        cmm[i][nc[i]] = l.mm;
        csen[i][nc[i]] = l.senal;
        nc[i]++;
      }
    }
  }
  for (uint8_t i = 0; i < 2; i++) {
    for (uint8_t a = 0; a < nc[i]; a++) {
      uint8_t cerca = 0;
      for (uint8_t b = 0; b < nc[i]; b++) {
        if (a != b && abs(cmm[i][a] - cmm[i][b]) <= 20) cerca++;
      }
      if (cerca < 2) continue;  // menos de tres lecturas juntas: suelta
      vistos[i]++;
      reflejo[i].hay = true;
      if (cmm[i][a] > reflejo[i].dMax) reflejo[i].dMax = cmm[i][a];
      if (cmm[i][a] < dMin[i]) dMin[i] = cmm[i][a];
      if (csen[i][a] > reflejo[i].senalMax) reflejo[i].senalMax = csen[i][a];
    }
  }
  for (uint8_t i = 0; i < 2; i++) {
    Serial.print(F("  Sensor "));
    Serial.print(i + 1);
    Serial.print(F(": "));
    Serial.print(n[i] / 3);
    Serial.print(F(" lecturas/s. "));
    if (!reflejo[i].hay) {
      Serial.println(F("Sin mano no ve nada a menos de 45 cm."));
    } else {
      Serial.print(F("Sin mano vio algo "));
      Serial.print(vistos[i]);
      Serial.print(F(" veces, de "));
      Serial.print(dMin[i]);
      Serial.print(F(" a "));
      Serial.print(reflejo[i].dMax);
      Serial.print(F(" mm, con senal de hasta "));
      Serial.print(reflejo[i].senalMax);
      Serial.println(F(" kcps: lo ignoro."));
      Serial.println(F("    Una mano a esa distancia solo cuenta si su senal es el doble. Si era tu mano, escribe c."));
    }
  }
  for (uint8_t i = 0; i < 2; i++) olvidar(mano[i]);
}

void estadistica() {
  Serial.println(F("  Pon la mano quieta sobre un sensor. Mido en 2 s, durante 3 s..."));
  delay(2000);
  long n[2] = { 0, 0 }, ok[2] = { 0, 0 };
  float suma[2] = { 0, 0 }, suma2[2] = { 0, 0 }, sigma[2] = { 0, 0 }, senal[2] = { 0, 0 };
  int mn[2] = { 9999, 9999 }, mx[2] = { -1, -1 };
  unsigned long fin = millis() + 3000;
  while ((long)(fin - millis()) > 0) {
    for (uint8_t i = 0; i < 2; i++) {
      Lectura l;
      if (!leer(i, l)) continue;
      n[i]++;
      tSensor[i] = millis();
      if (!valida(i, l)) continue;
      ok[i]++;
      suma[i] += l.mm;
      suma2[i] += (float)l.mm * l.mm;
      sigma[i] += l.sigma;
      senal[i] += l.senal;
      if (l.mm < mn[i]) mn[i] = l.mm;
      if (l.mm > mx[i]) mx[i] = l.mm;
    }
  }
  for (uint8_t i = 0; i < 2; i++) {
    Serial.print(F("  Sensor "));
    Serial.print(i + 1);
    Serial.print(F(": "));
    Serial.print(n[i] / 3.0, 1);
    Serial.print(F(" lecturas/s, "));
    Serial.print(n[i] - ok[i]);
    Serial.print(F(" no validas"));
    if (ok[i] > 1) {
      float prom = suma[i] / ok[i];
      float var = suma2[i] / ok[i] - prom * prom;
      Serial.print(F("; promedio "));
      Serial.print(prom, 1);
      Serial.print(F(" mm, ruido "));
      Serial.print(sqrt(var > 0 ? var : 0), 1);
      Serial.print(F(" mm, de "));
      Serial.print(mn[i]);
      Serial.print(F(" a "));
      Serial.print(mx[i]);
      Serial.print(F(" mm, sigma "));
      Serial.print(sigma[i] / ok[i], 1);
      Serial.print(F(" mm, senal "));
      Serial.print(senal[i] / ok[i], 0);
      Serial.print(F(" kcps"));
    }
    Serial.println(F("."));
  }
  for (uint8_t i = 0; i < 2; i++) olvidar(mano[i]);
}

// ---------- reporte ----------

bool verCrudas = false, grafica = false, reportando = false;
int8_t duenoAntes = 0;
bool avisoFinal = false;

int cuadro() { return (int)round(s / PASO) + 1; }

void imprimirMano(uint8_t i) {
  Serial.print(F("mano "));
  Serial.print(i + 1);
  Serial.print(F(": "));
  if (mano[i].presente) {
    Serial.print((int)mano[i].filtrada);
    Serial.print(F(" mm"));
  } else if (mano[i].filtrada >= 0) {
    Serial.print(F("llegando"));
  } else {
    Serial.print(F("-"));
  }
}

void reportar() {
  if (grafica || verCrudas) return;
  bool mueve = enMarcha() && jogMotor < 0;
  bool hay = mano[0].presente || mano[1].presente;  // una lectura suelta no llena el monitor
  if (!mueve && !hay) {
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
  Serial.print(F(" rpm | "));
  imprimirMano(0);
  Serial.print(F(", "));
  imprimirMano(1);
  Serial.println();
}

void eventos() {
  if (dueno != duenoAntes) {
    if (dueno && !verCrudas && !grafica) {
      Serial.print(F("Manda la mano "));
      Serial.println(dueno);
    }
    duenoAntes = dueno;
    avisoFinal = false;
  }
  if (dueno && v == 0 && !avisoFinal && !verCrudas && !grafica) {
    if (dueno == 1 && s >= RECORRIDO) {
      Serial.println(F("Ultimo cuadro: toda la pelicula esta en el tambor 1. Espera a la mano 2."));
      avisoFinal = true;
    } else if (dueno == 2 && s <= 0) {
      Serial.println(F("Primer cuadro: toda la pelicula esta en el tambor 2. Espera a la mano 1."));
      avisoFinal = true;
    }
  }
}

void ayuda() {
  Serial.println();
  Serial.println(F("Praxiboscopic - dos tambores: dos motores, dos manos, velocidades reales"));
  Serial.println(F("  mano 1 -> hacia el tambor 1; mano 2 -> hacia el tambor 2"));
  Serial.println(F("  35 cm -> 6 fps, 25 -> 15, 15 -> 24, 3 cm -> 30 fps; la suelta al pasar de 40 cm"));
  Serial.println(F("  LED L: destello cada segundo = en espera; fijo = girando; parpadeo rapido = sin sensor"));
  Serial.println(F("  Con todo quieto:"));
  Serial.println(F("  ?   esta lista"));
  Serial.println(F("  1   el motor 1 da una vuelta hacia el tambor 1 y regresa; 2, lo mismo con el motor 2"));
  Serial.println(F("  i   la pelicula simulada vuelve al cuadro 1 (toda en el tambor 2)"));
  Serial.println(F("  u   la pelicula simulada pasa al cuadro 120 (toda en el tambor 1)"));
  Serial.println(F("  c   calibrar otra vez, sin manos"));
  Serial.println(F("  e   estadistica de los dos sensores con la mano quieta"));
  Serial.println(F("  v   ver cada lectura de los sensores (otra v lo quita)"));
  Serial.println(F("  g   numeros para el Serial Plotter (otra g los quita)"));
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

void comando(char c) {
  if (c != '?' && c != 'v' && c != 'g' && enMarcha()) {
    Serial.println(F("  Espera a que todo se detenga."));
    return;
  }
  switch (c) {
    case '?': ayuda(); break;
    case '1':
    case '2':
      jogMotor = c - '1';
      jogMeta = PULSOS_POR_VUELTA;
      jogPausa = 0;
      Serial.print(F("  Motor "));
      Serial.print(c);
      Serial.println(F(": una vuelta hacia el tambor 1 y de regreso. Los dos motores deben girar igual."));
      break;
    case 'i': ponerEn(0); break;
    case 'u': ponerEn(RECORRIDO); break;
    case 'c': calibrar(); break;
    case 'e': estadistica(); break;
    case 'v':
      verCrudas = !verCrudas;
      if (!verCrudas) Serial.println(F("  Lecturas ocultas."));
      break;
    case 'g':
      grafica = !grafica;
      if (!grafica) Serial.println(F("  Grafica apagada."));
      break;
    default: Serial.println(F("  No conozco ese comando. Escribe ? para ver la lista.")); break;
  }
}

// ---------- arranque y ciclo ----------

unsigned long tControl = 0, tSondeo = 0, tReporte = 0, tConteo = 0, tReintento = 0, tGrafica = 0;

void setup() {
  for (uint8_t i = 0; i < 2; i++) {
    digitalWrite(PIN_PUL[i], LOW);
    pinMode(PIN_PUL[i], OUTPUT);
    pinMode(PIN_DIR[i], OUTPUT);
    digitalWrite(PIN_DIR[i], DIR_HACIA_1[i]);
    olvidar(mano[i]);
    mano[i].tLect = 0;
    mano[i].ultima = -1;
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
  Wire.begin();
  digitalWrite(SDA, LOW);  // sin las resistencias internas a 5 V: las placas de SparkFun traen las suyas a 3,3 V
  digitalWrite(SCL, LOW);
  Wire.setClock(400000);
  Wire.setWireTimeout(3000, true);  // un cable flojo no congela el programa
  sensoresOk = iniciarSensores();
  if (sensoresOk) calibrar();
  else Serial.println(F("Sin sensores. Los vuelvo a buscar cada 2 s."));
  Serial.println(F("La pelicula simulada esta en el cuadro 1, toda en el tambor 2: acerca la mano al sensor 1."));
  tControl = micros();
  tReporte = tConteo = tReintento = millis();
}

void loop() {
  unsigned long ahora = millis();

  // sensores: cada 4 ms se pregunta a cada uno si tiene lectura nueva
  if (sensoresOk) {
    if (micros() - tSondeo >= 4000) {
      tSondeo = micros();
      for (uint8_t i = 0; i < 2; i++) {
        Lectura l;
        if (!leer(i, l)) continue;
        tSensor[i] = millis();
        contLecturas[i]++;
        bool ok = valida(i, l);
        manoLectura(mano[i], ok, l.mm, tSensor[i]);
        if (verCrudas) {
          Serial.print(F("s"));
          Serial.print(i + 1);
          Serial.print(F(" estado "));
          Serial.print(l.estado);
          Serial.print(F("  "));
          Serial.print(l.mm);
          Serial.print(F(" mm  sigma "));
          Serial.print(l.sigma);
          Serial.print(F("  senal "));
          Serial.print(l.senal);
          Serial.println(ok ? F("  ok") : F("  descartada"));
        }
      }
    }
    for (uint8_t i = 0; i < 2; i++) {
      if ((long)(millis() - tSensor[i]) > 300) {
        Serial.print(F("  El sensor "));
        Serial.print(i + 1);
        Serial.println(F(" dejo de dar lecturas: freno y lo vuelvo a buscar."));
        sensoresOk = false;
        tReintento = ahora;
        break;
      }
    }
  } else if (!enMarcha() && ahora - tReintento >= 2000) {
    tReintento = ahora;
    sensoresOk = iniciarSensores();
    if (sensoresOk) {
      Serial.println(F("Sensores listos."));
      calibrar();
    }
  }
  ahora = millis();  // después de leer los sensores
  for (uint8_t i = 0; i < 2; i++) {
    if (sensoresOk) manoTiempo(mano[i], ahora);
    else olvidar(mano[i]);
  }

  // quién manda: la primera mano que llegó, mientras siga ahí
  bool a1 = mano[0].presente, a2 = mano[1].presente;
  if (jogMotor >= 0) dueno = 0;
  else if (a1 && a2) {
    if (dueno == 0) dueno = (long)(mano[0].desde - mano[1].desde) <= 0 ? 1 : 2;
  } else dueno = a1 ? 1 : a2 ? 2 : 0;

  // la película y los motores, cada 2 ms
  unsigned long us = micros();
  if (us - tControl >= 2000) {
    float dt = (us - tControl) / 1000000.0;
    tControl = us;
    if (dt > 0.02) dt = 0.02;
    pasoPelicula(fpsMano(mano[0]), fpsMano(mano[1]), dt);
    pasoJog(dt);
    seguir(0);
    seguir(1);
  }

  // reporte
  eventos();
  if (ahora - tConteo >= 1000) {
    for (uint8_t i = 0; i < 2; i++) {
      lecturasSeg[i] = contLecturas[i];
      contLecturas[i] = 0;
    }
    tConteo = ahora;
  }
  if (ahora - tReporte >= 250) {
    tReporte = ahora;
    reportar();
  }
  if (grafica && ahora - tGrafica >= 20) {
    tGrafica = ahora;
    Serial.print(F("mano1_mm:"));
    Serial.print(mano[0].ultima < 0 ? 0 : mano[0].ultima);
    Serial.print(F(" mano2_mm:"));
    Serial.print(mano[1].ultima < 0 ? 0 : mano[1].ultima);
    Serial.print(F(" fps_x10:"));
    Serial.println((int)(v / PASO * 10));
  }

  // LED «L»
  if (enMarcha()) digitalWrite(LED_BUILTIN, HIGH);
  else if (!sensoresOk) digitalWrite(LED_BUILTIN, ahora % 200 < 100 ? HIGH : LOW);
  else digitalWrite(LED_BUILTIN, ahora % 1000 < 40 ? HIGH : LOW);

  // comandos
  if (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r' || c == ' ') return;
    while (Serial.available()) Serial.read();
    comando(c);
  }
}
