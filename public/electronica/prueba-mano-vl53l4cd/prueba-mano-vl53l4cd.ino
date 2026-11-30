// Praxiboscopic · la mano mueve el motor, con el sensor VL53L4CD de SparkFun (SEN-18993) y un Arduino de 5 V.
//
// Prueba de banco de la mesa de dos tambores (ADR-0011): la mano sobre el sensor mueve UN motor, más rápido entre más
// cerca, con la misma tabla, el mismo filtro y la misma rampa que el modelo del visor. Al quitar la mano, el motor
// frena y se detiene justo en un cuadro (cada 40° del eje). No es el programa de la obra: un solo sensor, un solo
// sentido, sin destello ni final de película.
//
// Hay un programa gemelo para el VL53L0X de UNIT (prueba-mano-vl53l0x): todo es igual salvo el sensor, para
// comparar cómo se siente la mano con cada uno.
//
// Biblioteca: «VL53L4CD» de Pololu (Herramientas → Administrar bibliotecas → buscar VL53L4CD → la de Pololu).
//
// Conexión
//   Driver:  10 → PUL+   (en el Mega, 12)   ← cambia: ya no es el 2
//             3 → DIR+
//           GND → PUL− y DIR−
//   Sensor: 3V3 → 3.3V del Arduino (¡no al 5V!: la placa no tiene regulador y aguanta 3,5 V)   GND → GND
//           SDA → A4   SCL → A5   (en el Mega, SDA al 20 y SCL al 21)
//           INT y SHUT sin cable. El sensor mira hacia arriba y la mano se acerca desde arriba.
// El programa apaga las resistencias internas del Arduino en SDA y SCL, que jalarían esas líneas a 5 V: quedan solo
// las de la placa de SparkFun, a 3,3 V.
// El pulso sale del 10 porque ahí lo hace el Timer1 del Arduino por sí solo: así leer el sensor no le quita ritmo
// al motor.
//
// Lo que hace la mano (como el modelo):
//   más de 35 cm: no hay mano          35 cm → 6 fps     25 cm → 15 fps     15 cm → 24 fps     3 cm → 30 fps
//   entre puntos se interpola. La mano tiene que quedarse 150 ms antes de que el motor arranque; la lectura pasa
//   por un filtro de 60 ms y la película acelera y frena a 2 m/s². Ya tomada, la mano la suelta al pasar de 40 cm o
//   tras 100 ms sin verla. Este sensor ve desde 1 mm.
//
// El LED «L» de la placa:
//   destello corto cada segundo → en espera, sin mano
//   encendido fijo              → el motor está girando
//   parpadeo rápido             → el sensor no responde: revisa sus cuatro cables
//
// Monitor serie a 115200 baudios, con fin de línea «Nueva línea». Comandos:
//   ?   esta lista
//   e   estadística: con la mano quieta, 3 s de lecturas (cuántas por segundo, promedio, ruido, perdidas)
//   g   gráfica: manda los números para el Serial Plotter (Herramientas → Serial Plotter); otra g la quita
//   d   cambia el sentido de giro (solo con el motor quieto)

#include <Wire.h>
#include <VL53L4CD.h>

// ---------- el sensor: lo único que cambia entre los dos programas ----------

VL53L4CD sensor;
#define NOMBRE_SENSOR "VL53L4CD (SparkFun)"
const int SENSOR_MIN_MM = 1;  // lee desde 1 mm

bool iniciarSensor() {
  sensor.setTimeout(100);
  if (!sensor.init()) return false;
  sensor.setRangeTiming(20, 0);  // 20 ms por lectura, una tras otra: unas 50 por segundo, con menos ruido que a 10 ms
  sensor.startContinuous();
  return true;
}

// Sin esperar: devuelve true si hay una lectura nueva. mm = -1 si no ve nada.
bool leerSensor(int &mm) {
  if (!sensor.dataReady()) return false;
  uint16_t r = sensor.read(false);
  // estado 0 y sigma de 15 mm o menos: de fábrica el sensor da por buena una lectura con sigma de hasta 40 mm, y
  // esas eran las lecturas fantasma
  bool segura = sensor.ranging_data.range_status == 0 && sensor.ranging_data.sigma_mm <= 15;
  mm = (segura && r > 0 && r < 1300) ? (int)r : -1;
  return true;
}

// ---------- de aquí para abajo, igual en los dos programas ----------

#if defined(__AVR_ATmega2560__) || defined(__AVR_ATmega1280__)
const int PIN_PUL = 12;  // OC1B del Mega
#elif defined(__AVR_ATmega328P__) || defined(__AVR_ATmega168__)
const int PIN_PUL = 10;  // OC1B del Uno y del Nano
#else
#error "Este programa usa el Timer1 de un Arduino Uno, Nano o Mega"
#endif
const int PIN_DIR = 3;

// la obra (ADR-0011): 9 cuadros de 36 mm por vuelta del núcleo, rampa de 2 m/s²
const float PULSOS_POR_VUELTA = 3200;                      // DM542: SW5 ON, SW6 ON, SW7 OFF, SW8 ON
const float PULSOS_POR_CUADRO = PULSOS_POR_VUELTA / 9;     // 355,6
const float ACEL = 2000.0 / 324.0 * PULSOS_POR_VUELTA;     // 2 m/s² en pulsos/s²: 19 753
const float F0 = 400;                                      // pulsos/s al arrancar y al llegar al cuadro
const float FILTRO_MS = 60;
const unsigned long ESPERA_MANO_MS = 150;
const int SALIDA_MM = 400;                 // ya tomada, la mano suelta la película al pasar de aquí (entra a 350)
const uint8_t LECTURAS_ENTRADA = 5;        // lecturas dentro del alcance que pide la espera de 150 ms
const unsigned long HUECO_ENTRADA_MS = 60; // mientras espera, un hueco más largo la descarta
const unsigned long HUECO_SALIDA_MS = 100; // ya tomada, la suelta tras este tiempo sin verla
const unsigned long SENSOR_MUDO_MS = 250;  // sin lecturas este tiempo: el sensor falló, se frena
const int TABLA_MM[] = { 350, 250, 150, 30 };
const float TABLA_FPS[] = { 6, 15, 24, 30 };
const uint16_t PULSO_TICKS = 160;          // 10 µs en alto a 16 MHz (el DM542 pide 2,5)

// estado del motor, compartido con la interrupción
volatile unsigned long pos = 0;      // pulsos dados desde el arranque
volatile unsigned long paroEn = 0;   // pulso en el que se detiene
volatile bool hayParo = false;
volatile bool girando = false;
float f = 0;                         // pulsos/s que se mandan ahora

// estado de la mano
int ultimaMm = -1;                   // última lectura (-1: nada)
float filtrada = -1;                 // -1: no hay mano
unsigned long manoDesde = 0;          // cuándo empezó a verse
unsigned long manoVista = 0;          // última lectura dentro del alcance
bool presente = false;                // ya pasó la espera: la mano mueve el motor
uint8_t cuenta = 0;                   // lecturas dentro del alcance desde que empezó a verse
int med[3];
uint8_t nmed = 0;
unsigned long tLectura = 0;
float fpsMano = 0;                   // lo que pide la mano
bool sensorOk = false;
bool sensorMudo = false;
bool grafica = false;
bool ida = true;
int lecturasSeg = 0, contLecturas = 0;
unsigned long tConteo = 0, tControl = 0, tReporte = 0, tReintento = 0;
bool reportando = false;

// Cada pulso termina en la comparación B del Timer1. Aquí se cuenta y, si toca, se detiene en el cuadro.
ISR(TIMER1_COMPB_vect) {
  pos++;
  if (hayParo && pos >= paroEn) {
    TCCR1B = _BV(WGM13) | _BV(WGM12);  // reloj parado
    TCCR1A = _BV(WGM11) | _BV(WGM10);  // el pin deja el timer y queda en bajo
    girando = false;
    hayParo = false;
  }
}

uint16_t topDe(float hz) { return (uint16_t)(F_CPU / hz) - 1; }

// Timer1 en PWM rápido con TOP = OCR1A (modo 15): un pulso de 10 µs por periodo en OC1B. Los cambios de velocidad
// se aplican al terminar el periodo en curso, sin saltos.
void arrancar() {
  f = F0;
  noInterrupts();
  TCCR1B = 0;  // parado y en modo normal: OCR1A y OCR1B se escriben directo
  TCCR1A = 0;
  OCR1A = topDe(F0);
  OCR1B = PULSO_TICKS - 1;
  TCNT1 = OCR1A - 2;
  TIFR1 = _BV(OCF1B);
  TIMSK1 |= _BV(OCIE1B);
  hayParo = false;
  girando = true;
  TCCR1A = _BV(COM1B1) | _BV(WGM11) | _BV(WGM10);
  TCCR1B = _BV(WGM13) | _BV(WGM12) | _BV(CS10);  // sin divisor: 16 MHz
  interrupts();
}

// primer borde de cuadro en x o después
unsigned long cuadroDesde(unsigned long x) {
  unsigned long k = (x * 9UL + 3199UL) / 3200UL;
  unsigned long b = (k * 3200UL + 4UL) / 9UL;
  if (b < x) b = ((k + 1) * 3200UL + 4UL) / 9UL;
  return b;
}

float fpsDe(float mm) {
  if (mm <= TABLA_MM[3]) return TABLA_FPS[3];
  for (int i = 0; i < 3; i++) {
    if (mm <= TABLA_MM[i] && mm >= TABLA_MM[i + 1]) {
      float t = (TABLA_MM[i] - mm) / (float)(TABLA_MM[i] - TABLA_MM[i + 1]);
      return TABLA_FPS[i] + t * (TABLA_FPS[i + 1] - TABLA_FPS[i]);
    }
  }
  return 0;
}

void sinMano() {
  filtrada = -1;
  manoDesde = 0;
  presente = false;
  nmed = 0;
  cuenta = 0;
}

int mediana(int a, int b, int c) { return max(min(a, b), min(max(a, b), c)); }

// Una lectura nueva. Correcciones del 28-nov-2026 respecto al modelo, porque con el SparkFun se movía solo y hacía
// cosas raras pasando los 35 cm:
//   - mediana de las tres últimas lecturas dentro del alcance: un salto suelto no cuenta
//   - para tomar la película la mano tiene que estar a 35 cm o menos 150 ms y en al menos 5 lecturas
//   - ya tomada, la suelta hasta pasar de 40 cm (de 35 a 40 cm sigue a 6 fps) o tras 100 ms sin verla
void procesar(int mm, unsigned long ahora) {
  float dt = tLectura ? (float)(ahora - tLectura) : FILTRO_MS;
  tLectura = ahora;
  ultimaMm = mm;
  contLecturas++;
  int limite = presente ? SALIDA_MM : TABLA_MM[0];
  if (mm >= SENSOR_MIN_MM && mm <= limite) {
    med[nmed % 3] = mm;
    if (nmed < 255) nmed++;
    int x = nmed >= 3 ? mediana(med[0], med[1], med[2]) : mm;
    if (filtrada < 0) {
      filtrada = x;
      manoDesde = ahora;
      cuenta = 0;
    } else {
      filtrada += (x - filtrada) * (1 - exp(-dt / FILTRO_MS));
    }
    manoVista = ahora;
    if (cuenta < 255) cuenta++;
  }
  if (grafica) {
    Serial.print(F("mano_mm:"));
    Serial.print(mm < 0 ? 0 : mm);
    Serial.print(F(" filtrada_mm:"));
    Serial.print(filtrada < 0 ? 0 : (int)filtrada);
    Serial.print(F(" fps_x10:"));
    Serial.println((int)(f / PULSOS_POR_CUADRO * 10));
  }
}

// cada 2 ms: la velocidad que pide la mano, con rampa; sin mano, frena al siguiente cuadro que alcance
void controlar(float dt) {
  bool g;
  unsigned long p;
  noInterrupts();
  g = girando;
  p = pos;
  interrupts();
  if (!g) f = 0;
  float objetivo = fpsMano * PULSOS_POR_CUADRO;
  if (objetivo > 0) {
    if (!g) {
      arrancar();
      return;
    }
    noInterrupts();
    hayParo = false;  // la mano volvió mientras frenaba
    interrupts();
    if (f < objetivo) f = min(objetivo, f + ACEL * dt);
    else f = max(objetivo, f - ACEL * dt);
    if (f < F0) f = F0;
    OCR1A = topDe(f);
  } else if (g) {
    if (!hayParo) {
      unsigned long d = (unsigned long)(f * f / (2 * ACEL)) + 2;
      unsigned long b = cuadroDesde(p + d);
      noInterrupts();
      paroEn = b;
      hayParo = true;
      interrupts();
    }
    long resta = (long)(paroEn - p);
    float fs = resta > 0 ? sqrt(2 * ACEL * resta) : F0;
    f = max(F0, min(f, fs));
    OCR1A = topDe(f);
  }
}

void reportar() {
  if (grafica) return;
  bool g = girando;
  bool hay = presente;
  if (!g && !hay) {
    if (reportando) {
      unsigned long p;
      noInterrupts();
      p = pos;
      interrupts();
      Serial.print(F("  sin mano: motor quieto en el cuadro "));
      Serial.println((p * 9UL + 1600UL) / 3200UL);
      reportando = false;
    }
    return;
  }
  reportando = true;
  Serial.print(F("  mano "));
  if (hay) {
    Serial.print(ultimaMm);
    Serial.print(F(" mm (filtrada "));
    Serial.print((int)filtrada);
    Serial.print(F(") pide "));
    Serial.print(fpsMano, 1);
    Serial.print(F(" fps"));
  } else {
    Serial.print(F("fuera: frena al cuadro"));
  }
  Serial.print(F(" | motor "));
  Serial.print(f / PULSOS_POR_CUADRO, 1);
  Serial.print(F(" fps | "));
  Serial.print(lecturasSeg);
  Serial.println(F(" lecturas/s"));
}

// con la mano quieta: cuántas lecturas por segundo, promedio, ruido y perdidas
void estadistica() {
  if (girando) {
    Serial.println(F("  Espera a que el motor se detenga."));
    return;
  }
  Serial.println(F("  Pon la mano quieta sobre el sensor, a la altura que quieras. Mido en 2 s, durante 3 s..."));
  delay(2000);
  long n = 0, perdidas = 0, mn = 9999, mx = -1;
  float suma = 0, suma2 = 0;
  unsigned long fin = millis() + 3000;
  while ((long)(fin - millis()) > 0) {
    int mm;
    if (!leerSensor(mm)) continue;
    if (mm < 0) {
      perdidas++;
      continue;
    }
    n++;
    suma += mm;
    suma2 += (float)mm * mm;
    if (mm < mn) mn = mm;
    if (mm > mx) mx = mm;
  }
  Serial.print(F("  "));
  Serial.print(NOMBRE_SENSOR);
  Serial.print(F(": "));
  Serial.print((n + perdidas) / 3.0, 1);
  Serial.print(F(" lecturas/s, "));
  Serial.print(perdidas);
  Serial.println(F(" sin mano."));
  if (n > 1) {
    float prom = suma / n;
    float var = suma2 / n - prom * prom;
    Serial.print(F("  promedio "));
    Serial.print(prom, 1);
    Serial.print(F(" mm, ruido (desviacion) "));
    Serial.print(sqrt(var > 0 ? var : 0), 1);
    Serial.print(F(" mm, de "));
    Serial.print(mn);
    Serial.print(F(" a "));
    Serial.print(mx);
    Serial.println(F(" mm."));
  }
  sinMano();
  tLectura = 0;
}

void ayuda() {
  Serial.println();
  Serial.print(F("Praxiboscopic - la mano mueve el motor - sensor "));
  Serial.println(F(NOMBRE_SENSOR));
  Serial.println(F("  35 cm -> 6 fps, 25 -> 15, 15 -> 24, 3 cm -> 30 fps; mas de 35 cm: no hay mano"));
  Serial.println(F("  LED L: destello cada segundo = en espera; fijo = girando; parpadeo rapido = sin sensor"));
  Serial.println(F("  ?   esta lista"));
  Serial.println(F("  e   estadistica: 3 s de lecturas con la mano quieta"));
  Serial.println(F("  g   numeros para el Serial Plotter (otra g los quita)"));
  Serial.println(F("  d   cambiar el sentido de giro (con el motor quieto)"));
  Serial.println();
}

void setup() {
  digitalWrite(PIN_PUL, LOW);
  pinMode(PIN_PUL, OUTPUT);
  pinMode(PIN_DIR, OUTPUT);
  digitalWrite(PIN_DIR, HIGH);
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  delay(300);
  ayuda();
  Wire.begin();
  digitalWrite(SDA, LOW);  // sin las resistencias internas a 5 V: la placa de SparkFun trae las suyas a 3,3 V
  digitalWrite(SCL, LOW);
  Wire.setClock(400000);
  Wire.setWireTimeout(3000, true);  // un cable flojo no congela el programa
  sensorOk = iniciarSensor();
  if (sensorOk) Serial.println(F("Sensor listo. Acerca la mano."));
  else Serial.println(F("El sensor no responde: revisa VIN, GND, SDA y SCL. Lo vuelvo a buscar cada 2 s."));
  tConteo = tControl = tReporte = tReintento = millis();
}

void loop() {
  unsigned long ahora = millis();

  // el sensor
  if (!sensorOk) {
    sinMano();
    if (!girando && ahora - tReintento >= 2000) {  // se busca con el motor ya quieto: buscarlo detiene el programa
      tReintento = ahora;
      sensorOk = iniciarSensor();
      if (sensorOk) {
        Serial.println(F("Sensor listo. Acerca la mano."));
        tLectura = 0;
        sensorMudo = false;
      }
    }
  } else {
    int mm;
    if (leerSensor(mm)) {
      procesar(mm, millis());
      sensorMudo = false;
    } else if (tLectura && (long)(ahora - tLectura) > (long)SENSOR_MUDO_MS && !sensorMudo) {
      sensorMudo = true;
      sinMano();
      Serial.println(F("  El sensor dejo de dar lecturas: freno el motor y lo vuelvo a buscar."));
      sensorOk = false;
      tReintento = ahora;
    }
  }
  // Las restas de tiempo van con signo y con la hora de después de leer. Antes «ahora» se tomaba antes de la lectura:
  // la resta sin signo daba un número enorme y una sola lectura suelta arrancaba el motor sin la espera de 150 ms.
  ahora = millis();
  if (filtrada >= 0) {
    long hueco = (long)(ahora - manoVista);
    if (!presente) {
      if (hueco > (long)HUECO_ENTRADA_MS) sinMano();
      else if ((long)(ahora - manoDesde) >= (long)ESPERA_MANO_MS && cuenta >= LECTURAS_ENTRADA) presente = true;
    } else if (hueco > (long)HUECO_SALIDA_MS) {
      sinMano();
    }
  }
  fpsMano = presente ? fpsDe(min(filtrada, (float)TABLA_MM[0])) : 0;

  // el motor, cada 2 ms
  unsigned long us = micros();
  if (us - tControl >= 2000) {
    float dt = (us - tControl) / 1000000.0;
    tControl = us;
    controlar(dt);
  }

  // lecturas por segundo y reporte
  if (ahora - tConteo >= 1000) {
    lecturasSeg = contLecturas;
    contLecturas = 0;
    tConteo = ahora;
  }
  if (ahora - tReporte >= 250) {
    tReporte = ahora;
    reportar();
  }

  // LED «L»
  if (girando) digitalWrite(LED_BUILTIN, HIGH);
  else if (!sensorOk) digitalWrite(LED_BUILTIN, ahora % 200 < 100 ? HIGH : LOW);
  else digitalWrite(LED_BUILTIN, ahora % 1000 < 40 ? HIGH : LOW);

  // comandos
  if (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r' || c == ' ') return;
    while (Serial.available()) Serial.read();
    switch (c) {
      case '?': ayuda(); break;
      case 'e': estadistica(); break;
      case 'g':
        grafica = !grafica;
        if (!grafica) Serial.println(F("  Grafica apagada."));
        break;
      case 'd':
        if (girando) {
          Serial.println(F("  Espera a que el motor se detenga."));
        } else {
          ida = !ida;
          digitalWrite(PIN_DIR, ida ? HIGH : LOW);
          Serial.println(ida ? F("  Sentido: ida.") : F("  Sentido: regreso."));
        }
        break;
      default: Serial.println(F("  No conozco ese comando. Escribe ? para ver la lista.")); break;
    }
  }
}
