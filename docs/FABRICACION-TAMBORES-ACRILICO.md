<!-- Generado por scripts/fabricar.mjs --base=acrilico (ADR-0020); vuelve a generarlo tras cambiar la mesa: node scripts/fabricar.mjs --base=acrilico [--espesor=6] -->

# Mesa de dos tambores · base de acrílico · paquete para el taller

30/11/2026 · piso, cubierta en dos capas y torres de los motores de acrílico transparente de 5 mm, en lugar del MDF. Las paredes, la tapa trasera, las tapas, las bridas, la ventana y las piezas impresas son las que ya están hechas: no se vuelven a cortar ni a imprimir. Solo se suma una pieza impresa (I19). La mesa baja 1,5 mm: mide 123,5 mm de alto. Las pestañas de arriba de las paredes y de la tapa trasera miden lo que la cubierta de MDF: se liman 1 mm antes de armar (paso 4).

## Qué hay aquí

- `laser/`: 6 archivos. Cada hoja en DXF R12 y SVG, y un PDF a escala 1:1, con las piezas acomodadas en hojas de 90 × 60 cm (87 × 57 útiles) y el kerf ya compensado. Las piezas opcionales van en su propio archivo (`-opcionales`).
- `impresion-3d/`: 1 STL, el separador de la copa. Cada uno trae todas las copias que van.
- `mesa-tambores-acrilico-taller.zip`: todo lo anterior y este README, para mandarlo de una vez.

## Texto para el taller de corte láser

```text
Hola, buen día. Quiero cotizar un corte láser CO2 con material incluido, para recoger en CDMX.

1) Acrílico transparente (cristal) de 5 mm: 13 piezas (piso, cubierta en dos capas, cuatro costados y cuatro placas de torre, y dos piezas de prueba) en 1 hoja de 90 × 60 cm, unos 14 m de corte. Archivo mesa-tambores-acrilico-transparente-5mm-hoja-1.
2) Opcional, del mismo acrílico: 7 piezas chicas (marco y dos topes de la fuente, y cuatro cuñas), unos 2 m de corte. Archivo mesa-tambores-acrilico-transparente-5mm-opcionales-hoja-1. Solo si se las confirmo.

Detalles:
- Archivos a escala real en milímetros: DXF R12 (abre en AutoCAD 2010/2013, CorelDRAW y LightBurn), y los mismos en SVG y PDF. Rojo = corte, azul = marcado vectorial ligero, negro = rótulo grabado (opcional).
- Las piezas encajan con la mano, sin tornillos y sin golpes: las ranuras ya vienen 0,3 mm más anchas que el espesor y 1 mm más largas que su pestaña. Los archivos ya traen compensado un kerf de 0,2 mm: si el de su máquina es distinto, avísenme y se los mando ajustados.
- Antes de cortar todo, por favor midan con vernier el espesor real de la hoja y corten primero la pieza de prueba E10 y la llave E11. La E11 debe entrar de canto con la mano en la ranura del centro de la fila de abajo (5,3 mm), sin golpes y sin bailar. Si la hoja no mide 5 mm, o la llave aprieta, les mando los archivos con el espesor medido; se regeneran en un minuto.
- Con su película protectora por las dos caras: todo queda a la vista y no debe rayarse. No hace falta pulir cantos.
- Por favor cotícenme por separado material y minutos de corte, y el tiempo de entrega.

Gracias.
```

## Por qué las ranuras ya no van justas

En la versión de MDF cada ranura medía exactamente el espesor nominal de lo que recibe y el largo exacto de su pestaña. Los archivos ya traían el kerf compensado, así que eso fue lo que salió. El MDF y el acrílico reales miden un poco más que su nominal, y paredes y torres entraron a martillazos; casi no se pudieron sacar. El acrílico, además, no se deja apretar: a presión se estrella.

| Encaje | Versión de MDF | Esta versión |
|---|---|---|
| Ancho de las ranuras (pestañas de pared, torres, marco y topes) | el espesor justo | 0,3 mm más (paredes de 3 mm: 3,3 mm; torres de 5: 5,3 mm; marco y topes de la fuente: 5,8 mm, para que entren también los de MDF) |
| Largo de las ranuras | el de la pestaña | 1 mm más, medio en cada punta: ahí no importa el hueco |
| Dientes de la cubierta y del piso que pasan por la tapa trasera | justos | 0,5 mm más angostos de cada lado |
| Barreno de los 608 | 22 mm, a presión | 22,1 mm, deslizante, con una gota de epóxico en la orilla |
| Barreno de los ejes de las guías | 7,9 mm, a presión | 8 mm, deslizante, con epóxico |
| Barrenos de las espigas impresas | justos | 0,2 mm más, con epóxico |
| Hueco del motor en el collar | 42,6 mm | 42,8 mm |

## Piezas de corte láser

Cada pieza lleva su código grabado en la cara que no se ve con la mesa armada. La E10 y la E11 se cortan primero. Las opcionales (E07, E08, E09) solo se cortan si las de MDF se rompen al desarmar la mesa: las ranuras sirven para las dos.

| Código | Pieza | Cant. | Material | mm | Paso | Qué hace |
|---|---|---|---|---|---|---|
| E01 | Piso | 1 | Acrílico transparente 5 mm | 394 × 268 | 1 | Base de todo: en sus ranuras entran las paredes de acrílico, las torres de los motores, el marco y los topes de la fuente; los cinchos de los drivers y de las tarjetas pasan por sus ranuras chicas. Sobresale 8 mm de las paredes al frente y a los lados. Por abajo lleva cuatro patas de hule a 18 mm de las orillas |
| E02 | Cubierta (capa de arriba) | 1 | Acrílico transparente 5 mm | 394 × 282 | 5 | Lleva los dos 608 de los tambores, los ejes de las guías y el hueco donde gira el brazo tensor; todo lo de arriba se posiciona con ella · Cemento para acrílico por las orillas y alrededor de los barrenos, con los 608 ya puestos y las dos capas prensadas: entra solo entre las caras |
| E03 | Contracubierta (capa de abajo) | 1 | Acrílico transparente 5 mm | 394 × 282 | 5 | Le hace tope a los 608 de la capa de arriba, lleva el 608 de arriba del pivote y recibe las pestañas de las paredes, las torres y el marco de la fuente |
| E04 | Costado de torre | 4 | Acrílico transparente 5 mm | 54 × 119 | 2 | Cuatro iguales: dos por motor. Abajo entran en el piso, arriba en la contracubierta; sostienen el collar del motor y la placa del segundo 608. La torre se baja sobre el motor ya parado en el piso: con el collar puesto, su conector no pasa. La muesca de abajo deja paso a los cables |
| E05 | Collar del motor | 2 | Acrílico transparente 5 mm | 67 × 54 | 2 | El cuerpo del motor entra en su hueco cuadrado de 42,8 mm: no gira ni se mueve. Queda 21 mm arriba del piso, sobre el conector del motor, así que entra por el lado del eje. Forrar el hueco con cinta de espuma si queda juego |
| E06 | Placa del segundo 608 | 2 | Acrílico transparente 5 mm | 67 × 54 | 2 | Lleva el segundo 608 del eje del tambor, 25 mm abajo del de la cubierta: el tambor no cabecea. El 608 entra justo, sin golpes, y una gota de epóxico en la orilla lo fija |
| E07 | Marco de la fuente | 1 | Acrílico transparente 5 mm | 116 × 119 | 1 | La fuente se para detrás de él, contra la tapa trasera; por la ventana se ven sus bornes |
| E08 | Tope de la fuente | 2 | Acrílico transparente 5 mm | 30 × 25 | 1 | Dos: no dejan que la fuente se corra de lado |
| E09 | Cuña | 4 | Acrílico transparente 5 mm | 16 × 46 | 12 | Dos (y dos de repuesto): entran por las ventanas de los dientes de la cubierta y aprietan la tapa trasera. Se sacan jalando de la cabeza |
| E10 | Pieza de prueba (ranuras, 608 y eje) | 1 | Acrílico transparente 5 mm | 100 × 82 | prueba | Se corta primero. La llave E11 (acrílico) va de canto en la fila de abajo y una pestaña de pared de acrílico (o la A11) en la de en medio. La ranura del centro es la de los archivos (5,3 y 3,3 mm): debe entrar con la mano, sin golpes, y sin bailar. Con un 608 se prueba su barreno (22,1 mm) y con la varilla el del eje (8 mm): en acrílico los dos entran deslizantes, sin apretar. Si la del centro aprieta o baila, se regeneran los archivos con lo medido |
| E11 | Llave de prueba (acrílico) | 1 | Acrílico transparente 5 mm | 30 × 12 | prueba | Tira del mismo acrílico: se mete de canto en las ranuras de abajo de la E10 |

## Piezas impresas nuevas

La cubierta de acrílico mide 10 mm en lugar de 11. El brazo tensor apoya en el 608 de la copa, que cuelga de la cara de abajo: sin más, quedaría 1 mm alto y su rodillo rozaría con la brida el borde de la película. Un separador impreso entre la copa y la contracubierta la baja a su lugar, y con ella el brazo, el AS5600 y su imán. Los tambores apoyan en el 608 de la capa de arriba y quedan 0,5 mm más arriba que con el MDF: cabe en el milímetro de margen de sus bridas, y no hay calza que los baje.

| Código | Archivo | Pieza | Piezas | Paso | Cómo imprimir |
|---|---|---|---|---|---|
| I19 | `I19-separador-copa-1-pieza.stl` | Separador de la copa del pivote de 1 mm | **1** | 5 | Acostado. Capa de 0,1 o 0,2 mm para que salga del espesor justo; 100 % de relleno |

- I19 Separador de la copa del pivote de 1 mm: estanca, 0.7 cm³, 0.9 g y 2 min cada una en una Bambu A1

## La varilla

Con la cubierta más delgada cambian algunos tramos. Si ya cortaste los de la versión de MDF, sirven así:

| Tramo | Versión de MDF | Esta versión | Si ya está cortado |
|---|---|---|---|
| 2 × tambores | 98,5 mm | 98 mm | Sirve. Si aún no está pegado, lo que sobra (0,5 mm) va arriba de la brida; si ya lo está, queda 0,5 mm arriba del eje del motor dentro del cople, en lugar de 1 |
| 2 × guías | 67,5 mm | 66,5 mm | Sirve: lo que sobra (1 mm) queda abajo, dentro de la caja |
| 1 × rodillo tensor | 60,5 mm | 60,5 mm | Sirve igual |
| 1 × pivote | 40 mm | 40 mm | Sirve igual |

## Cómo se arma

Los mismos pasos que muestra *Mechanical Simulation → Ensamble sin tornillos* con la base de acrílico (`?demo=tambores&base=acrilico&ensamble=1`). Lo que cambia frente al MDF: la torre se arma completa antes de bajarla, nada entra a golpes, los 608 llevan una gota de epóxico, la cubierta se pega con cemento para acrílico, las pestañas de arriba de las paredes se liman y la copa del pivote lleva su separador.

**1. Piso, marco de la fuente y varilla**
   - Probar primero la pieza E10: la llave E11 y una pestaña de pared entran en la ranura del centro con la mano, sin golpes. Si aprietan, se regeneran los archivos con el espesor medido antes de cortar lo demás.
   - Cortar la varilla de 8 mm en sus seis tramos: 2 de 98 mm (tambores), 2 de 66,5 (guías), 1 de 60,5 (rodillo tensor) y 1 de 40 (pivote). Los de las guías se usan en el paso 5.
   - Pegar las cuatro patas de hule por abajo del piso E01, en las esquinas, con el centro a 18 mm de las dos orillas.
   - Encajar el marco E07 y los dos topes E08 en las ranuras del piso E01. Las torres todavía no: van sobre los motores en el paso 2.
   - Entran: E01, rubber-feet, E07, E08 ×2

**2. Motores, torres, coples y segundo 608**
   - En la mesa de trabajo, poner el cople en el eje de cada motor, 10 mm arriba de su cara, con el prisionero sobre la cara plana del eje, y apretarlo.
   - Parar cada motor en el piso, en su lugar, con el conector hacia el frente de la mesa: es el lado abierto de la torre y da hacia su DM542.
   - Armar cada torre completa en la mesa de trabajo, sin el 608: las pestañas del collar E05 y de la placa E06 en los huecos de un costado E04, y luego el otro costado sobre las dos a la vez. El acrílico no se abre como el MDF: no se fuerza.
   - Bajar la torre sobre su motor: el hueco del collar entra por el lado del eje, el barreno de la placa pasa sobre el cople y las pestañas de los costados entran en las ranuras del piso. El collar queda arriba del conector. Primero el motor y luego la torre: con el collar puesto, el conector ya no pasa.
   - Meter un 608 por arriba en el barreno de cada placa E06, al ras: entra justo, sin golpes. Una gota de epóxico en la orilla, por fuera del rodamiento, lo fija.
   - Para la prueba de la electrónica, meter por el 608 de cada torre un tramo de varilla de los tambores de 98 mm hasta el cople y apretar el prisionero, sin pegar nada: se saca antes del paso 6.
   - Entran: motor-17hs8401, coupling-5-8, E04 ×4, E05 ×2, E06 ×2, bearing-608, epoxy
   - Epóxico: Una gota en la orilla de cada 608 de las placas E06, por arriba y por fuera del rodamiento

**3. Electrónica en el piso**
   - La fuente de pie detrás del marco E07, con los bornes hacia él, la espalda a 4 mm de la orilla trasera del piso (donde va la tapa) y centrada entre los topes E08. Mide 159 mm y los topes se cortaron para una de 199, así que se pega al piso con dos tiras de cinta doble cara.
   - Cada DM542 delante de su motor con dos cinchos; el ESP32 (en su placa de expansión, o suelto con jumpers hembra en sus pines), los reguladores y la resistencia con un cincho cada uno. El amarre de cada cincho va arriba: por debajo del piso solo pasa la tira, que libran las patas.
   - La protoboard con su adhesivo. Cablear potencia y señales con las mismas conexiones ya probadas en banco (visor de conexiones, electronica.html): con las paredes de acrílico todo queda a la vista, así que conviene peinar los cables.
   - Entran: psu-24v-5a, psu-tape, driver-dm542, esp32-expansion, esp32, buck-lm2596, led-resistor, breadboard-kit, cable-ties
   - Cinta doble cara de gel: Dos tiras de 14 cm entre la fuente y el piso, a lo largo
   - Cinchos: Por las ranuras chicas del piso: dos sobre cada driver y uno sobre cada regulador y la resistencia (la placa del ESP32 lleva dos por sus barrenos)

**4. Paredes de acrílico**
   - Con la cubierta de 10 mm, las pestañas de arriba de las paredes A01, A02 y A03 y de la tapa trasera A04 asomarían 1 mm sobre ella: limar 1 mm la punta de cada una, a escuadra, antes de armar. Las de abajo asoman 0,5 mm bajo el piso: las patas las libran.
   - Quitar la película protectora de la cara de adentro de cada pared; la de afuera, al final.
   - Encajar el frente A01 y los costados A02 y A03 en las ranuras del piso: las esquinas entran holgadas, no se fuerzan ni se pegan.
   - Entran: A01, A02, A03, file-flat

**5. Cubierta doble**
   - Pegar la copa impresa del pivote (I05) bajo la contracubierta E03 con sus tres espigas y epóxico, con el separador I19 (1 mm) entre las dos: las espigas pasan por sus barrenos. Con la cubierta más delgada, baja la copa y con ella el brazo tensor, que queda a la altura de la película.
   - Bajar la E03 sobre las pestañas de las paredes, las torres y el marco de la fuente: cada una entra en su ranura con la mano y las paredes quedan atrapadas.
   - Meter los dos 608 de los tambores en la cubierta E02 (entran justos, sin golpes) y bajarla sobre la E03 con los ejes de las guías como guía. Las pestañas de las paredes, ya limadas, quedan al ras.
   - Prensar las dos capas y pasar cemento para acrílico con la aguja por las orillas y alrededor de los barrenos, lejos de los 608: entra solo entre las caras. Una hora sin mover.
   - Meter el 608 de arriba del pivote desde el hueco: apoya en la copa.
   - Entran: E02, E03, I05, I19, bearing-608, epoxy
   - Cemento para acrílico: Cloroformo o diclorometano con aplicador de aguja, por las orillas de la cubierta E02 y alrededor de sus barrenos, con las dos capas prensadas: entra solo entre las caras. Se consigue en las tiendas de plásticos
   - Epóxico: En las tres espigas de la copa I05, que entran en la contracubierta E03 por abajo

**6. Tambores**
   - Pegar con epóxico cada núcleo impreso (I01) a su eje de 98 mm, con 2 mm de eje arriba.
   - Pegar con cianoacrilato la brida de abajo A06 (barreno de 11,7) y la de arriba A07 (8,2) a las orillas del núcleo.
   - Bajar cada tambor por su 608 de la cubierta y el de la torre hasta el cople y apretar el prisionero: el cubo apoya en la pista interior del 608.
   - Entran: I01, A06 ×2, A07 ×2, shaft-8mm, epoxy, ca-glue
   - Epóxico: En el eje de 8 mm, en el tramo que queda dentro del cubo del núcleo I01
   - Cianoacrilato: En las dos orillas del núcleo I01, donde asientan las bridas A06 (abajo) y A07 (arriba)

**7. Guías y brazo tensor**
   - Pegar con epóxico los ejes de 66,5 mm de las guías en la cubierta, a plomo.
   - Rondana M8, guía (I02 con dos 608 y sus bridas A08 pegadas con cianoacrilato) y tapón I07.
   - Brazo I04 pegado al eje del pivote, eje del rodillo en su casquillo, rodillo I03 con sus 608 y bridas A09, tapón I07.
   - Resorte del brazo a la mitad del brazo y al ancla I15; tapa del imán (I06) en la punta de abajo del eje y el AS5600 en la ranura de la copa.
   - Entran: I02, I03, I04, I06, I07, I15, A08 ×4, A09 ×2, washers-m8, dancer-spring, as5600, epoxy, ca-glue
   - Epóxico: En la punta de abajo del eje de cada guía: el tramo que entra en la cubierta
   - Rondana M8: Una bajo cada guía, sobre la cubierta: el 608 de abajo apoya en ella
   - Cianoacrilato: En las orillas de los cuerpos I02 (guías) e I03 (rodillo tensor), donde asientan sus bridas A08 y A09
   - Epóxico: En el eje del pivote, donde entra el cubo del brazo I04, y en el eje del rodillo tensor, donde entra en el casquillo del brazo
   - Epóxico: La tapa I06 en la punta de abajo del eje del pivote, y el imán en la cara de abajo de la tapa

**8. Ventana, LED, sensor de marcas y lente**
   - Pegar con cianoacrilato las dos guías N02 a la placa N01 y encajarla en su ranura.
   - Cabeza del LED (I11) con el disipador, el LED y el tubo del condensador (I12), pegada a la cubierta con dos espigas I16; brazo del sensor de marcas (I14) con el F249 amarrado con un cincho.
   - Cuna de la lente (I13) con sus dos espigas I16 pegadas: las espigas entran en las dos ranuras del frente y se jalan al tope de adelante; el talón de la cuna queda contra la pared de acrílico. La lente descansa en la V por su cuerpo fijo (donde dice YONGNUO), no por el anillo de enfoque, y se sujeta con un cincho por las dos muescas. Se enfoca con el anillo de la lente, en MF.
   - Entran: N01, N02 ×2, I11, I12, I13, I14, I16, led-10w, led-heatsink, condenser, sensor-f249, lens-50mm, ca-glue, epoxy, cable-ties
   - Cianoacrilato: Las dos guías N02 sobre la placa N01
   - Epóxico: Dos espigas I16 entre la cabeza del LED (I11) y la cubierta
   - Epóxico: Dos espigas I16 en la ceja de la cuna de la lente (I13), pegadas solo a la cuna: en la cubierta entran sueltas, al tope de adelante de sus ranuras
   - Silicón transparente: Una gota en la orilla de cada lente del condensador, dentro del tubo I12 (no está en la lista de compras: sirve cualquier silicón)
   - Cincho: Amarra el F249 debajo de su brazo I14, por sus dos barrenos
   - Cincho de nylon o de velcro: Por las dos muescas de la cuna I13, sobre el cuerpo fijo de la lente: apretado sin deformar el barril

**9. Postes**
   - Pegar con epóxico las espigas de los cuatro postes (I08) y los dos postes huecos (I09) en la cubierta.
   - Pasar el bus I2C de cada sensor por su poste hueco.
   - Entran: I08, I09, jumpers-hh, epoxy
   - Epóxico: En la espiga de cada poste I08 y en el tubo de abajo de cada poste hueco I09: lo que entra en la cubierta

**10. Tapas y sensores de mano**
   - Abrochar cada tapa A05 en sus tres postes (la del tambor 2, volteada).
   - Poner cada VL53L4CD con su tira de pines en ángulo y cubrirlo con su capuchón con canal (I10): el canal tapa los cables hasta el poste hueco.
   - Entran: A05 ×2, I10, hand-sensor, pin-headers

**11. Película**
   - Meter la punta de la cola del tambor 1 en la ranura de su núcleo y enrollarla; pasar la película por la guía 1, la ventana, la guía 2 y el rodillo tensor hasta el tambor 2.
   - Con el programa en banco, tensar a 1,5 N y probar las dos manos.
   - Entran: film

**12. Tapa trasera y cuñas**
   - Empujar la tapa trasera A04 sobre los dientes del piso, de los costados y de la cubierta.
   - Bajar las dos cuñas E09 por las ventanas de los dientes de la cubierta hasta que aprieten. Quitar la película protectora de afuera de las paredes.
   - Entran: A04, E09 ×4

## Si el acrílico no mide 5 mm

Mide la hoja con vernier en tres puntos y regenera todo con ese valor: `node scripts/fabricar.mjs --base=acrilico --espesor=5.2`. Ranuras, dientes, alturas y calzas se recalculan. Más delgado que 5 mm no sirve: los tambores quedarían altos y su brida de abajo rozaría la película.
