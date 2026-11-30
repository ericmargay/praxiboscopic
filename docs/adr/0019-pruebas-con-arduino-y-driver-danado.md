# ADR-0019 · Las pruebas de banco se hacen con un Arduino de 5 V, y la mesa necesita sus dos drivers

**Contexto.** El 24 y 25-nov-2026 Eric intentó mover el motor 1 y no se movió con nada.

- Primero con la LILYGO T7-S3 y los 2N4401 (ADR-0018). Después pidió probar «rápidamente con un Arduino y sin transistores».
- Con el Arduino Uno tampoco giró, ni con el programa de dos motores ni con el de uno solo.
- En sus fotos todo coincidía: 2 a PUL+, 3 a DIR+, los dos GND a PUL− y DIR−, ENA libre, interruptores en 1,00 A y 3200 pulsos, 24 V medidos en la fuente y la polaridad bien en los dos extremos.
- Las fotos no mostraban el LED del driver, y el dato tardó en aparecer: **el driver no encendía ningún LED.** El verde (PWR) queda fijo siempre que al DM542 le llegan de 20 a 50 V.
- Eric cambió el driver por el otro: encendió el LED y el motor giró con `prueba-un-motor-arduino.ino`.
- Después preguntó si la obra se puede terminar con un solo driver para los dos motores.

**Decisión.**

- **Las pruebas de banco de motores y LED se hacen con un Arduino de 5 V** (Uno, Nano o Mega), directo, sin transistores ni reguladores:
  - `public/electronica/prueba-motores-arduino/`: 2 y 3 a PUL+ y DIR+ del driver 1; 4 y 5 al driver 2; GND a PUL− y DIR−.
  - `public/electronica/prueba-un-motor-arduino/`: solo 2 y 3.
  - `public/electronica/prueba-led-arduino/`: el pin 8 va a la compuerta del IRLZ44N por 220 Ω, con 10 kΩ de la compuerta a tierra, y GND a la tierra del circuito. Aquí las tierras sí se unen. Desde el 28-nov-2026 va sin IR2101 ni regulador de 12 V (ver abajo). El comando `m` da destellos de 100 µs a 200 por segundo para medir la corriente con el multímetro en la resistencia de 3,3 Ω: a 24 por segundo la lectura salta. Marca el promedio, unos 245 mV con 3,6 A de pico (amperes = mV / 68).
  - `public/electronica/prueba-velocidad-arduino/`: los pines 2 y 3 del de un motor, a las velocidades de la obra (6, 15, 24 y 30 fps = 40, 100, 160 y 200 rpm) con la rampa de 2 m/s². Mide el ritmo real de pulsos y avisa si el Arduino se atrasa. A 30 fps son 10 667 pulsos/s, uno cada 94 µs: las cuentas de la rampa solo se hacen en la subida y la bajada.
  - `public/electronica/prueba-mano-vl53l0x/` y `prueba-mano-vl53l4cd/`: la mano sobre un sensor mueve un motor, con la tabla, el filtro, la espera y la rampa del modelo (`defaultReelControl`). Al quitar la mano frena y queda en un cuadro. Son gemelos para comparar los dos sensores: el de UNIT a 5V y el de SparkFun a 3.3V. El pulso sale del Timer1 (pin 10; 12 en el Mega), porque cada lectura I2C detiene el programa casi un milisegundo y a 30 fps sale un pulso cada 94 µs.
  - `public/electronica/prueba-tambores-arduino/`: los dos motores y los dos SparkFun con la película de 5 s simulada (28-nov-2026). Cada motor sigue los pulsos que le tocan a su tambor según la película enrollada (`woundAngle` del modelo, grosor 0,217 mm), así que giran a velocidades distintas: a 24 fps, de 151 a 160 rpm. Copia del `ReelController` el frenado al final, el paro en un cuadro y la regla de «manda la primera mano». El Timer1 corre libre a 2 MHz con un canal por motor en modo «toggle» (pines 10 y 9). El sensor 1 pasa a 0x2A con el sensor 2 apagado por su SHUT (pin 4); la placa de SparkFun trae 10 kΩ a 3,3 V en SHUT, así que el Arduino solo lo baja o lo suelta.
  - `public/electronica/prueba-velocidad-tambores-arduino/` y `prueba-manos-simuladas-arduino/` (28-nov-2026, cuando un motor que giraba empezó a vibrar): los pines de `prueba-tambores`, sin sensores, para no reconectar nada.
    - El de velocidad mueve cada motor por separado, primero una vuelta lenta (20 rpm) y luego 6, 15, 24 y 30 fps con la rampa, y después los dos juntos. El Timer1 cuenta los pulsos y para solo, así que cada ida y regreso termina exacto en la marca del eje. Si un motor vibra ya en la vuelta lenta, la causa son los cables o el driver, no la velocidad.
    - El de manos simuladas cambia los sensores por un guion: mano 1 y mano 2 a 35, 15 y 3 cm, y las dos manos juntas. Así se revisa el sentido de giro.
  - `public/electronica/prueba-sensores-arduino/`: los cuatro sensores de la mesa a la vez, para revisarlos con los cables ya puestos en la estructura. Deja quietos los pines de los motores. Cada medio segundo da una línea:
    - las dos manos (SparkFun, con la misma regla de sigma ≤ 15 mm);
    - el AS5600 del brazo tensor, a 3.3V en el mismo bus y con DIR a GND: el ángulo, el estado del imán (los bits MD, ML y MH) y el AGC; con `z` se marca el cero del brazo;
    - el F249, en el pin 2 con interrupción: tapado o libre, y la cuenta de marcas.

    El LM393 del F249 no tiene histéresis. Por eso una marca nueva solo cuenta si el haz estuvo libre al menos 1 ms; lo demás se cuenta como rebote, y el número de rebotes se muestra porque importará para disparar el destello.
  - El AS5600 no es un tope: mide la tensión de la película a través del brazo (ADR-0011).
- **Con el Arduino, el LED va solo con el MOSFET** (28-nov-2026, a pregunta de Eric, que ya había encendido LEDs así):
  - El IRLZ44N es de nivel lógico. Su hoja de datos garantiza 25 mΩ con 5 V en la compuerta y 35 mΩ con 4 V. Con el pulso de 3,6 A disipa 0,3 W mientras dura el destello, casi nada en promedio.
  - La resistencia de compuerta es de 220 Ω: limita a unos 20 mA la corriente del pin al cargar la compuerta, y los flancos quedan en uno o dos microsegundos. Sirve una de 1 kΩ, con flancos de unos microsegundos. La de 10 Ω no: el pin daría más de 100 mA.
  - El IR2101 se puso para el ESP32, que solo da 3,3 V. Con 3,3 V la hoja de datos del IRLZ44N no garantiza nada: su umbral va de 1 a 2 V, así que conduce, pero cuánto cambia de una pieza a otra. Se queda en el diseño solo si la placa final es de 3,3 V; con una placa de 5 V sobra, igual que su regulador de 12 V.
- **Sentido de giro.** Vista desde arriba, con la ventana al frente, la mesa tiene el tambor 1 a la izquierda. La película sale por el lado de afuera de cada tambor (`reelsGeometry`), así que los dos giran en el mismo sentido:
  - con la mano 1 (película hacia el tambor 1), sentido horario;
  - con la mano 2, antihorario.

  Los motores van parados con el eje hacia arriba y giran igual que su tambor. Si un motor gira al revés, se intercambian en su driver los dos cables de una misma bobina (A+ con A−), con la fuente desenchufada; así queda bien para todos los programas. Un cable de A cruzado con uno de B hace vibrar al motor.
- **La mano en los programas de banco es más estricta que en el modelo** (28-nov-2026, tras ver al SparkFun moverse solo):
  - una lectura cuenta si su estado es 0 y su sigma es de 15 mm o menos; de fábrica el VL53L4CD acepta 40 mm;
  - se usa la mediana de las tres últimas lecturas;
  - para tomar la película hacen falta 150 ms y al menos 5 lecturas a 35 cm o menos;
  - ya tomada, la suelta al pasar de 40 cm o tras 100 ms sin verla;
  - la calibración sin manos ignora lo que el sensor ve repetido a la misma distancia, salvo con el doble de señal.

  Además, las restas de tiempo van con signo. El programa del 25-nov restaba sin signo una marca tomada después de
  «ahora», y una sola lectura suelta arrancaba el motor.
  - El pin 13 nunca va a un driver ni al LED de 10 W: el Arduino lo mueve al arrancar.
- **Los programas de prueba dicen en la placa lo que hacen.** El LED «L» da un destello corto cada segundo en espera y queda fijo mientras salen pulsos o destellos. Arrancan solos y repiten, para no depender del monitor serie. Lo que deja una salida fija en alto (la compuerta del MOSFET) pide confirmación.
- **Orden de diagnóstico cuando un motor no se mueve:**
  1. El LED verde del driver, junto a PUL+ (PWR/ALM). Apagado: medir los 24 V en los tornillos +V y GND del propio driver, no en la fuente. Si llegan, el driver no sirve.
  2. Con 24 V y sin señales, el eje debe quedar frenado.
  3. Los pares de bobinas, con la fuente desenchufada: unos 2 Ω entre los dos cables de cada bobina, medidos en las puntas que entran al driver.
  4. Las señales: el comando `v` deja las salidas en 5 V para medirlas entre PUL+ y PUL−, y entre DIR+ y DIR−.
- **La mesa conserva un driver por motor.** No se conectan los dos motores a un solo driver:
  - Cada tambor lleva su velocidad: el diámetro enrollado va de 103,1 a 109,2 mm y el motor que suelta se corrige con el brazo tensor (ADR-0011).
  - En serie girarían idénticos. Con 13,9 vueltas por tambor y 0,22 mm por capa, a media película sobrarían unos 67 mm de película floja; el brazo tensor solo empuja 22 mm.
- **El DM542 dañado se repone:** primero por garantía en UNIT; si no, se compra otro (AR3025). Un TB6600 sirve igual: mismas entradas PUL, DIR y ENA, 1 A y 3200 pulsos.

**Consecuencias.**

- El modelo (`ReelController` en `src/mech/reels.ts`) y el futuro programa de la obra aún no tienen la histéresis ni
  la tolerancia a huecos de la mano: hay que llevárselas cuando se confirmen en la mesa.
- El frenado al cuadro del `ReelController` llegaba con velocidad: con pasos de 2 ms se pasaba del cuadro hasta 2 mm y regresaba, y el motor daba un tirón de unos 20 pulsos hacia atrás al detenerse. Con los pasos de 16 ms del visor se pasa hasta 14 mm. En los programas de Arduino la curva de frenado ya usa la distancia que quedará después del paso, y el rebote es 0. En `src/mech/reels.ts` falta el mismo cambio.
- `prueba-tambores-arduino` no tiene brazo tensor (AS5600): los motores siguen el modelo sin corrección. Se prueba sin
  película, o con película mirando la tensión.

- No se sabe si el driver llegó dañado o se dañó en las pruebas. Nunca se le vio el LED encendido.
- Los cables del motor no se sacan con el driver encendido: se daña.
- Falta probar el motor 2 con el driver bueno, y los dos a la vez cuando llegue el repuesto.
- La prueba del LED con Arduino pasó a solo MOSFET el 28-nov-2026 y el LED encendió. Falta medir con `m` la corriente del destello.
- Las pruebas con la T7-S3 y los 2N4401 quedaron sin resultado: fallaron con el driver dañado y no se han repetido con el bueno.
- El visor de conexiones no dibuja el Arduino: sus montajes siguen con el ESP32 DevKitC y la T7-S3.
- Queda una observación de seguridad de las fotos: el cable azul del borne N de la fuente tiene hilos de cobre sueltos; hay que rehacer esa punta con la fuente desenchufada.
