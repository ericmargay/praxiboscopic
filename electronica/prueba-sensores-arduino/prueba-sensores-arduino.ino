// Praxiboscopic · prueba de los cuatro sensores de la mesa de dos tambores con un Arduino de 5 V (Uno, Nano o Mega).
//
// Para correrla con los cables ya puestos en la estructura: cada medio segundo dice en una línea qué ve cada sensor.
//   - mano 1 y mano 2: los SparkFun VL53L4CD sobre cada tambor (la distancia de la mano)
//   - brazo: el encoder magnético AS5600 del brazo tensor (su ángulo y si el imán está bien)
//   - marcas: el sensor de barrera F249 junto a la película (tapado o libre, y cuántas marcas han pasado)
// No mueve los motores: sus pines (10, 9, 3 y 5) quedan en bajo, así que los drivers pueden quedarse conectados.
//
// Qué hace cada uno en la obra (ADR-0011): las manos dan la velocidad; el AS5600 no es un tope, mide la tensión de la
// película a través del brazo tensor y con eso se corrige el motor que suelta; el F249 ve la marca negra de cada cuadro,
// dispara el destello y lleva la cuenta de los cuadros.
//
// Biblioteca: «VL53L4CD» de Pololu (la misma de prueba-tambores-arduino).
//
// Conexión (en el Mega, SDA es el 20 y SCL el 21):
//   Bus I2C, los tres en paralelo (los SparkFun también se pueden encadenar con su cable Qwiic):
//     3.3V → 3V3 de los dos SparkFun y VCC del AS5600 (¡nada del bus al 5V!)
//     GND  → GND de los tres
//     A4   → SDA de los tres
//     A5   → SCL de los tres
//   4   → SHUT del sensor de mano 2 (el pin 6 de su tira: GND, 3V3, SDA, SCL, INT, SHUT). El sensor 1 no lleva SHUT.
//   GND → DIR del AS5600 (OUT y GPO sin cable)
//   F249: 3.3V → VCC, GND → GND, 2 → DO (si trae AO, queda libre)
// Las resistencias del bus las traen los SparkFun (a 3,3 V); las internas del Arduino se apagan.
//
// Qué debe verse:
//   mano: la distancia en cm al poner la mano encima (hasta unos 40 cm); «--» sin mano
//   brazo: al girar el brazo (o el imán) el ángulo cambia sin saltos y dice «iman bien»
//   marcas: «tapado» con una tarjeta o la marca negra en la horquilla, «libre» al quitarla; cada vez suma una
//
// El LED «L» de la placa:
//   encendido fijo              → algo tapa la horquilla del F249
//   destello corto cada segundo → los cuatro responden
//   parpadeo rápido             → alguno no responde: el monitor serie dice cuál
//
// Monitor serie a 115200 baudios. Comandos:
//   ?   esta lista
//   b   buscar qué hay en el bus I2C (0x2A y 0x29 las manos, 0x36 el AS5600)
//   z   el ángulo de ahora queda como cero del brazo (en reposo)
//   m   la cuenta de marcas vuelve a cero
//   n   invertir el F249 (si dice «tapado» con la horquilla libre: hay plaquitas que trabajan al revés)

#include <Wire.h>
#include <VL53L4CD.h>

// tipos: van antes que todo porque el IDE de Arduino declara las funciones al principio del archivo
struct Lectura {
  int mm;
  uint8_t estado;
  uint16_t sigma;
};

// ---------- pines ----------

const uint8_t PIN_SHUT2 = 4;
const uint8_t PIN_MARCA = 2;  // con interrupción, para no perder una marca que pase rápido
#if defined(__AVR_ATmega2560__) || defined(__AVR_ATmega1280__)
const uint8_t PINES_MOTOR[4] = { 12, 11, 3, 5 };
#else
const uint8_t PINES_MOTOR[4] = { 10, 9, 3, 5 };
#endif

// ---------- sensores de mano ----------

const uint8_t DIR_SENSOR_1 = 0x2A;  // el sensor 2 se queda en 0x29
const uint16_t SIGMA_MAX = 15;      // mm: la misma regla de prueba-tambores
const uint8_t TIEMPO_LECTURA_MS = 20;

VL53L4CD sensor[2];
bool manosOk = false;
unsigned long tSensor[2] = { 0, 0 };  // última lectura que llegó
unsigned long tValida[2] = { 0, 0 };  // última lectura válida
int mmMano[2] = { -1, -1 };
unsigned long tReintento = 0;

// ---------- AS5600 ----------

const uint8_t DIR_AS5600 = 0x36;
const uint8_t REG_ESTADO = 0x0B;  // bit 5 MD: hay imán; bit 4 ML: muy débil (lejos); bit 3 MH: muy fuerte (cerca)
const uint8_t REG_CRUDO = 0x0C;   // ángulo crudo de 12 bits, 0x0C y 0x0D
const uint8_t REG_AGC = 0x1A;     // ganancia automática: de 0 a 128 a 3,3 V; a la mitad es lo ideal
const float BRAZO_MM = 44;        // largo del brazo tensor

bool brazoOk = false, imanBien = false;
int crudo = 0, cero = -1;
uint8_t estadoIman = 0, agc = 0;

// ---------- F249 ----------

// La plaquita compara con un LM393 sin histéresis: al pasar algo despacio, la salida puede rebotar unos microsegundos.
// Una marca nueva cuenta solo si el haz estuvo libre al menos 1 ms; lo demás se cuenta como rebote.
const unsigned long LIBRE_MIN_US = 1000;
volatile unsigned long marcas = 0, rebotes = 0, tTapo = 0, tLibre = 0, anchoUs = 0;
volatile bool tapado = false, invertido = false;
unsigned long marcasVistas = 0, rebotesVistos = 0;

void alCambiar() {
  bool t = (digitalRead(PIN_MARCA) == HIGH) != invertido;
  unsigned long ahora = micros();
  if (t && !tapado) {
    if (ahora - tLibre >= LIBRE_MIN_US || marcas == 0) {
      marcas++;
      tTapo = ahora;
    } else {
      rebotes++;
    }
  } else if (!t && tapado) {
    anchoUs = ahora - tTapo;
    tLibre = ahora;
  }
  tapado = t;
}

// ---------- bus I2C ----------

bool responde(uint8_t dir) {
  Wire.beginTransmission(dir);
  return Wire.endTransmission() == 0;
}

bool leerAs(uint8_t reg, uint8_t *b, uint8_t n) {
  Wire.beginTransmission(DIR_AS5600);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(DIR_AS5600, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) b[i] = Wire.read();
  return true;
}

void buscar() {
  Serial.println(F("  Bus I2C:"));
  int n = 0;
  for (uint8_t d = 1; d < 127; d++) {
    if (!responde(d)) continue;
    n++;
    Serial.print(F("    0x"));
    if (d < 16) Serial.print('0');
    Serial.print(d, HEX);
    if (d == DIR_AS5600) Serial.println(F("  AS5600 del brazo"));
    else if (d == DIR_SENSOR_1) Serial.println(F("  sensor de mano 1"));
    else if (d == 0x29) Serial.println(F("  sensor de mano 2 (o los dos, si aun no arrancan)"));
    else Serial.println();
  }
  if (!n) Serial.println(F("    nada: revisa 3.3V, GND, SDA y SCL"));
}

// Los dos sensores nacen en 0x29. Con el 2 apagado por su SHUT, el 1 pasa a 0x2A; después se enciende el 2.
// El RESET del Arduino no apaga los sensores: el 1 puede seguir en 0x2A de la vez anterior.
bool iniciarManos() {
  pinMode(PIN_SHUT2, OUTPUT);
  digitalWrite(PIN_SHUT2, LOW);
  delay(10);
  for (uint8_t i = 0; i < 2; i++) sensor[i].setTimeout(100);
  if (responde(0x29)) {
    if (sensor[0].getAddress() != 0x29) sensor[0].setAddress(0x29);  // nadie en 0x2A: solo cambia el número guardado
    if (!sensor[0].init()) {
      Serial.println(F("  El sensor de mano 1 responde pero no arranca."));
      return false;
    }
    sensor[0].setAddress(DIR_SENSOR_1);
  } else {
    sensor[0].setAddress(DIR_SENSOR_1);  // nadie en 0x29: el sensor 1 ya tenía su dirección nueva
    if (!sensor[0].init()) {
      Serial.println(F("  El sensor de mano 1 no responde: revisa su 3V3, GND, SDA y SCL."));
      return false;
    }
  }
  pinMode(PIN_SHUT2, INPUT);  // suelto: la resistencia de 10 kOhm de la placa lo sube a 3,3 V y el sensor 2 arranca
  delay(10);
  if (!sensor[1].init()) {
    Serial.println(F("  El sensor de mano 2 no responde: revisa sus cables y que su SHUT vaya al pin 4."));
    Serial.println(F("  Si su SHUT no estaba conectado, conectalo y desconecta el USB un momento."));
    return false;
  }
  for (uint8_t i = 0; i < 2; i++) {
    sensor[i].setRangeTiming(TIEMPO_LECTURA_MS, 0);
    sensor[i].startContinuous();
    tSensor[i] = tValida[i] = millis();
  }
  return true;
}

void leerManos() {
  for (uint8_t i = 0; i < 2; i++) {
    if (!sensor[i].dataReady()) continue;
    Lectura l;
    l.mm = sensor[i].read(false);
    l.estado = sensor[i].ranging_data.range_status;
    l.sigma = sensor[i].ranging_data.sigma_mm;
    if (sensor[i].last_status != 0) continue;
    tSensor[i] = millis();
    if (l.estado == 0 && l.mm >= 1 && l.mm <= 1300 && l.sigma <= SIGMA_MAX) {
      mmMano[i] = l.mm;
      tValida[i] = tSensor[i];
    }
  }
}

void leerBrazo() {
  uint8_t e, c[2], a;
  brazoOk = leerAs(REG_ESTADO, &e, 1) && leerAs(REG_CRUDO, c, 2) && leerAs(REG_AGC, &a, 1);
  if (!brazoOk) {
    imanBien = false;
    return;
  }
  estadoIman = e;
  crudo = ((c[0] & 0x0F) << 8) | c[1];
  agc = a;
  imanBien = (e & 0x20) && !(e & 0x18);
}

// diferencia de dos ángulos crudos, de −2048 a 2047 (cruza bien el 0/4095)
int diferencia(int a, int b) {
  int d = (a - b) & 4095;
  return d >= 2048 ? d - 4096 : d;
}

// ---------- reporte ----------

void imprimirMano(uint8_t i) {
  Serial.print(F("mano "));
  Serial.print(i + 1);
  Serial.print(' ');
  if (!manosOk) {
    Serial.print(F("sin respuesta"));
  } else if ((long)(millis() - tValida[i]) < 300 && mmMano[i] <= 400) {
    Serial.print(mmMano[i] / 10.0, 1);
    Serial.print(F(" cm"));
  } else {
    Serial.print(F("--"));
  }
}

void reportar() {
  Serial.print(F("  "));
  imprimirMano(0);
  Serial.print(F(" | "));
  imprimirMano(1);
  Serial.print(F(" | brazo "));
  if (!brazoOk) {
    Serial.print(F("sin respuesta"));
  } else {
    Serial.print(crudo * 360.0 / 4096, 1);
    Serial.print(F(" gr"));
    if (cero >= 0) {
      float g = diferencia(crudo, cero) * 360.0 / 4096;
      Serial.print(F(" ("));
      if (g >= 0) Serial.print('+');
      Serial.print(g, 1);
      Serial.print(F(" gr, rodillo "));
      Serial.print(g * PI / 180 * BRAZO_MM, 1);
      Serial.print(F(" mm)"));
    }
    Serial.print(F(", "));
    Serial.print(!(estadoIman & 0x20) ? F("sin iman") : (estadoIman & 0x08) ? F("iman muy cerca") : (estadoIman & 0x10) ? F("iman lejos") : F("iman bien"));
    Serial.print(F(" AGC "));
    Serial.print(agc);
  }
  noInterrupts();
  bool t = tapado;
  unsigned long n = marcas;
  interrupts();
  Serial.print(F(" | marcas "));
  Serial.print(t ? F("TAPADO") : F("libre"));
  Serial.print(F(", "));
  Serial.println(n);
}

void ayuda() {
  Serial.println();
  Serial.println(F("Praxiboscopic - los cuatro sensores de la mesa de dos tambores"));
  Serial.println(F("  mano: cm con la mano encima, -- sin mano | brazo: angulo del AS5600 | marcas: el F249"));
  Serial.println(F("  LED L: fijo = horquilla tapada; destello cada segundo = todo responde; rapido = algo no responde"));
  Serial.println(F("  ?   esta lista"));
  Serial.println(F("  b   buscar que hay en el bus I2C"));
  Serial.println(F("  z   el angulo de ahora queda como cero del brazo"));
  Serial.println(F("  m   la cuenta de marcas vuelve a cero"));
  Serial.println(F("  n   invertir el F249 (si dice TAPADO con la horquilla libre)"));
  Serial.println();
}

// ---------- arranque y ciclo ----------

unsigned long tReporte = 0, tBrazo = 0;

void setup() {
  for (uint8_t i = 0; i < 4; i++) {  // los motores, quietos
    digitalWrite(PINES_MOTOR[i], LOW);
    pinMode(PINES_MOTOR[i], OUTPUT);
  }
  pinMode(LED_BUILTIN, OUTPUT);
  // la salida del F249 sube a 3,3 V con su propia resistencia; la interna del Arduino la acerca a los 5 V y, si el cable
  // se suelta, deja la entrada en alto en lugar de al aire (se verá TAPADO fijo)
  pinMode(PIN_MARCA, INPUT_PULLUP);
  tapado = (digitalRead(PIN_MARCA) == HIGH) != invertido;
  attachInterrupt(digitalPinToInterrupt(PIN_MARCA), alCambiar, CHANGE);

  Serial.begin(115200);
  delay(300);
  ayuda();
  Wire.begin();
  digitalWrite(SDA, LOW);  // sin las resistencias internas a 5 V: el bus es de 3,3 V
  digitalWrite(SCL, LOW);
  Wire.setClock(400000);
  Wire.setWireTimeout(3000, true);  // un cable flojo no congela el programa
  buscar();
  manosOk = iniciarManos();
  if (manosOk) Serial.println(F("Sensores de mano listos."));
  else Serial.println(F("Sin sensores de mano. Los vuelvo a buscar cada 2 s."));
  leerBrazo();
  if (!brazoOk) Serial.println(F("El AS5600 no responde en 0x36: revisa su VCC (3.3V), GND, SDA y SCL."));
  if (tapado) Serial.println(F("El F249 dice TAPADO: si la horquilla esta libre, el DO esta suelto o la plaquita va al reves (n)."));
  Serial.println();
  tReporte = tReintento = millis();
}

void loop() {
  unsigned long ahora = millis();

  if (manosOk) {
    leerManos();
    for (uint8_t i = 0; i < 2; i++) {
      if ((long)(ahora - tSensor[i]) > 300) {
        Serial.print(F("  El sensor de mano "));
        Serial.print(i + 1);
        Serial.println(F(" dejo de dar lecturas: lo vuelvo a buscar."));
        manosOk = false;
        tReintento = ahora;
        break;
      }
    }
  } else if ((long)(ahora - tReintento) >= 2000) {
    tReintento = ahora;
    manosOk = iniciarManos();
    if (manosOk) Serial.println(F("  Sensores de mano listos."));
  }

  if ((long)(ahora - tBrazo) >= 50) {
    tBrazo = ahora;
    leerBrazo();
  }

  // cada marca nueva se anuncia al momento, con lo que tapó el haz
  noInterrupts();
  unsigned long n = marcas, w = anchoUs, r = rebotes, tl = tLibre;
  bool t = tapado;
  interrupts();
  if (n != marcasVistas && !t && micros() - tl >= LIBRE_MIN_US) {
    Serial.print(F("  marca "));
    Serial.print(n);
    Serial.print(F(": tapo el haz "));
    Serial.print(w / 1000.0, 1);
    Serial.print(F(" ms"));
    if (r != rebotesVistos) {
      Serial.print(F(", con "));
      Serial.print(r - rebotesVistos);
      Serial.print(F(" rebotes"));
    }
    Serial.println();
    marcasVistas = n;
    rebotesVistos = r;
  }

  ahora = millis();
  if ((long)(ahora - tReporte) >= 500) {
    tReporte = ahora;
    reportar();
  }

  bool todo = manosOk && brazoOk && imanBien;
  if (t) digitalWrite(LED_BUILTIN, HIGH);
  else if (todo) digitalWrite(LED_BUILTIN, ahora % 1000 < 40 ? HIGH : LOW);
  else digitalWrite(LED_BUILTIN, ahora % 200 < 100 ? HIGH : LOW);

  if (Serial.available()) {
    char k = Serial.read();
    while (Serial.available()) Serial.read();
    switch (k) {
      case '?': ayuda(); break;
      case 'b': buscar(); break;
      case 'z':
        if (brazoOk) {
          cero = crudo;
          Serial.print(F("  Cero del brazo en "));
          Serial.print(cero * 360.0 / 4096, 1);
          Serial.println(F(" gr."));
        } else {
          Serial.println(F("  El AS5600 no responde."));
        }
        break;
      case 'm':
        noInterrupts();
        marcas = 0;
        rebotes = 0;
        interrupts();
        marcasVistas = rebotesVistos = 0;
        Serial.println(F("  Marcas en cero."));
        break;
      case 'n':
        noInterrupts();
        invertido = !invertido;
        tapado = (digitalRead(PIN_MARCA) == HIGH) != invertido;
        interrupts();
        Serial.println(invertido ? F("  F249 invertido: tapado = salida en bajo.") : F("  F249 normal: tapado = salida en alto."));
        break;
      case '\n':
      case '\r':
      case ' ': break;
      default: Serial.println(F("  No conozco ese comando. Escribe ? para ver la lista.")); break;
    }
  }
}
