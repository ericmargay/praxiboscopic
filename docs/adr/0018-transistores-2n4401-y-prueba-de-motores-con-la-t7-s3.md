# ADR-0018 · Los transistores son 2N4401 y el visor de conexiones suma la prueba de motores con la T7-S3

**Contexto.** El 24-nov-2026 Eric quiso validar un motor y después los dos, antes de cablear el resto.

- El diseño pedía transistores 2N3904 para que las señales de 3,3 V enciendan las entradas de 5 V de los DM542. No venían en el pedido de UNIT (issue #14) y Steren no los vende. Eric compró 2N4401 en Steren.
- La placa que tiene a la mano es una LILYGO T7-S3 V1.1 (ESP32-S3), con los pines ya soldados. Pidió usar la hilera del pin 7, que trae una tierra.
- El visor de conexiones (ADR-0015) está dibujado con el ESP32 DevKitC, y sus diez pasos pasan por los reguladores antes de llegar al primer motor.
- Eric pidió ver esta conexión en el visor.

**Decisión.**

- **El transistor es el 2N4401** en todo el proyecto: mismas patas E-B-C que el 2N3904 y los mismos agujeros de la protoboard; aguanta 40 V y 600 mA. La lista de compras apunta al de Steren. El renglón conserva su id, `npn-2n3904`, porque de él cuelgan las marcas de la lista.
- **El visor tiene un segundo montaje**, `MOTOR_TEST` (`src/elec/wiring.ts`), en `electronica.html?prueba=motores`. Son cuatro pasos: la fuente sola, la T7-S3 con su riel de 5 V, el motor 1, y el motor 2 con los dos a la vez.
  - Las señales salen de la hilera del pin 7: 14 y 13 para el motor 1; 12 (en la placa dice «12-1») y 7 para el motor 2. No se usan el 3, que decide cosas al arrancar, ni TXD, que manda texto al encender.
  - Los 5 V de PUL+ y DIR+ salen del pin 5V de la placa, que son los del USB: no hacen falta los reguladores.
  - La tierra de la placa no se une con la de 24 V. Las entradas del driver están optoacopladas.
  - Resistencias y transistores van en los mismos agujeros que en el montaje completo: después no hay que moverlos.
  - Los drivers empiezan en 1,00 A, porque el cable del motor termina en un conector hembra y las bobinas pasan por jumpers.
- **La T7-S3 se dibuja volteada**, con los letreros de sus cuatro hileras tomados del mapa de pines de LILYGO. La hilera del 7 es la de adentro, del lado del botón Boot.
- **Los comentarios** hechos desde este montaje llevan `vista="motores"` (ADR-0014): sus pasos no se mezclan con los del montaje completo.

**Consecuencias.**

- El programa `prueba-motores-t7s3.ino` no cambió: con el transistor, el pin en alto sigue encendiendo la entrada del driver.
- Una prueba (`src/elec/wiring.test.ts`) revisa que el montaje arme su esquema, que todo salga de la hilera del 7, que el programa use los mismos pines y que la tierra de la placa no toque la de 24 V.
- El montaje completo sigue dibujado con el ESP32 DevKitC. Falta que Eric decida si la T7-S3 será la placa de la obra. Si lo es, hay que darle pines al LED, a las marcas y al bus I2C, y reescribir `prueba-banco.ino`.
- Nada de esto se ha probado en la mesa: ni el pin 5V de la T7-S3 alimentando las cuatro entradas, ni los 2N4401 de Steren.
- Las medidas de la T7-S3 en el modelo son aproximadas: 39 × 31 mm, de la wiki de LILYGO.
