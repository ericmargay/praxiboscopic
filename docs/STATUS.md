# Estado de Praxiboscopic

Actualizado: 5/11/2026. Puente entre sesiones: la siguiente arranca leyendo este archivo.

## Qué funciona (verificado)

| Área | Estado | Evidencia |
|---|---|---|
| Documento de animación, evaluación, render 2D, SVG | Implementado: capas, 9 tipos de elemento (círculo, rect, polígono, línea, Bézier, imagen, texto, grupo, modelo 3D), pistas numéricas (keyframes con 16 easings + Bézier CSS; expresiones periódicas), pistas de puntos (morph), deformaciones (squash, bend, taper, onda), ediciones y reemplazos por fotograma | `src/animation/*`, `animation.test.ts` |
| Cinco generadores paramétricos + texto → animación + adaptador de IA | Implementado; los cinco cierran el loop (prueba geométrica y de píxeles) | `src/animation/procedural/*` |
| Seamless loop: análisis y correcciones | Implementado: muestreo semiabierto, comparación de cierre con asignación húngara por conjuntos (elementos reciclados), corrección de pistas | `src/animation/loop.ts` |
| Generador de fotogramas con caché incremental | Implementado: hash por fotograma; 1 repintado al editar un fotograma, N al cambiar la animación | `src/frames/*`, `frames.test.ts` |
| Película física | Implementado: paso, márgenes, repeticiones, perforaciones, registro, sincronía, empalme, longitud, superficie transparente, coherencia con el recorrido y propuestas | `src/film/layout.ts`, `film.test.ts` |
| Vista desplegada + SVG + impresión | Implementado: canvas a px/mm, SVG en mm con fotogramas vectoriales, plan de páginas que corta entre fotogramas, compatibilidad medio ↔ ruta | `src/film/strip2d.ts`, `src/film/print.ts` |
| Mecánica | Implementado: recorrido de rodillos (correa sobre polígono convexo), diseño automático del rectángulo, transporte con motores de OMEGA (rpm, par, avisos), tambor y LED, sincronía, motor temporal analítico (µs) | `src/mech/*`, `mech.test.ts` |
| Óptica | Implementado: lente delgada, aumento, desenfoque por foco, brillo (lux, cd/m², contraste con ambiente) con la fotometría de OMEGA; medios transmisivos (ideal, inkjet, láser, laboratorio, fotolito); cartas de calibración; compositor de exposición (submuestras, perfil del destello, medio, inversión, desenfoque, persistencia normalizada) | `src/optics/*`, `optics.test.ts` |
| Exportaciones | Implementado: ZIP store, PDF con mm reales e imágenes JPEG/RGB, secuencia PNG + manifest, spritesheet, SVG, tira PNG/SVG, PDF por segmentos, BOM Markdown/CSV | `src/export/*`, `src/fabricate/bom.ts` |
| Interfaz | Implementado: shell con tres secciones y cuatro pestañas de estudio, editor completo, hoja de contactos, película, exportar, simulación 3D, laboratorio de tres paneles; estado único y persistente | `src/ui/*`, `capturas/*.png` |
| Escena three.js como visor de CAD | Implementado a escala 1:1 en mm: base con fuente, DM542, LM2596 y fusible dentro; motor NEMA 17 bajo el motriz con soporte, cople y dos 608; rodillos impresos que giran con φ/R; cinta con los fotogramas reales; ventana; cabeza del LED; sensor F249 sobre el borde; lente en su cuna; caja de control con protoboard, ESP32 en su placa de expansión, IR2101, IRLZ44N, S8050, capacitores, resistencias y jumpers; cables. Selección con clic o en el árbol, propiedades (medidas de catálogo y del modelo, especificaciones, conexiones, compra), ocultar, aislar, encuadrar, medir, rótulos, vista ortográfica, base transparente y vistas estándar. Tema claro sin focos ni niebla; ~370–610 draw calls | `src/three/mechScene.ts`, `src/three/parts.ts`, `capturas/mechanical-*.png` |
| Ensamble físico | Implementado: posiciones de todas las piezas y detección de choques; pruebas de que todo cabe, de que el motor cuelga del motriz y de que el haz del sensor cae en la marca | `src/mech/assembly.ts`, `assembly.test.ts` |
| Recorrido en festón | Implementado: rodillos abrazados por cualquiera de las dos caras (`sides`), diseño en zigzag de longitud exacta, espacio tras la ventana medido con rayos, par según los rodillos reales; controles en *Recorrido*. Con película sencilla toca la tinta (ADR-0009); con la laminada es la forma del video (ADR-0010) | `src/mech/path.ts`, `src/core/video.test.ts` |
| Una sola cara en los rodillos | Implementado: `rollerFaces` y `Derived.faces` cuentan los rodillos por cara y avisan si alguno toca la tinta; rectángulo con huella 4:3 (`aspectForFootprint`); placa de la ventana del lado de la lámpara; *Recorrido* muestra «Rodillos por cara» y «Tinta» | `src/mech/path.ts`, `src/core/project.ts`, `capturas/video-*.png` (no versionadas) |
| Película laminada | Implementado: `FilmSpec.laminate` (base y cubierta en mm); los rodillos de la cara de la tinta tocan la cubierta y solo dan una nota; `filmBending` avisa si el sándwich es demasiado rígido o delgado; *Recorrido* elige película, grosores y muestra «Grosor y rigidez»; la BOM suma rollo base y laminado | `src/film/layout.ts`, `src/mech/transport.ts`, `src/core/video.test.ts` |
| Video como fuente | Implementado: `scripts/video.mjs` (color BT.709 correcto, detección de cuadro repetido, paleta por k-medias), imagen con `sequence` repartida en la duración, a fps fijos o uno por cuadro, biblioteca *Videos*, `?video=&segundos=&fps=`; solo se repintan los fotogramas cuyas imágenes acaban de cargar | `src/core/video.ts`, `src/animation/*`, `src/frames/generator.ts` |
| Impresión con color gestionado | Implementado: PDF con perfil sRGB incrustado (ICCBased, validado con littleCMS), imágenes sin pérdida, página de colores del material, texto con acentos (WinAnsi), prueba de color de dos hojas y MP4 de vista previa; `scripts/imprimir.mjs` | `src/export/icc.ts`, `src/export/pdf.ts`, `impresion/` (no versionado) |
| Lista de compras en su página | Implementado (`compras.html`): totales por proveedor, renglones por tipo con miniatura 3D, detalle con la pieza en 3D a escala, precios en UNIT, Amazon y MercadoLibre, qué revisar antes de pagar, renglones fuera de la compra y comprados guardados en el navegador, CSV e impresión. Enlaza al simulador (`?bom=`) y el simulador a ella | `src/compras/*`, `capturas/compras.png` |
| Dos tambores con la mano (ADR-0011) | Implementado: recorrido abierto entre dos tambores con radio que crece al enrollar, colas transparentes, brazo tensor y AS5600; programa del ESP32 (`ReelController`: dos sensores de mano, filtro, espera, rampa de 2 m/s², frenado antes del final, paro con un fotograma centrado, dos manos, invitar, regresar sola); destello de 0,1 mm / v y cuadro fijo a 200 Hz; mesa de 394 × 268 mm con la electrónica dentro y a la vista (ADR-0012); escena 3D con tambores que giran y se llenan, tapas, sensores, conos y la mano del visitante; laboratorio con la planta de los tambores; lista de compras propia (`compras.html?demo=tambores`, `docs/COMPRAS-TAMBORES.md`) | `src/mech/reels.ts`, `reels.test.ts`, `capturas/tambores*.png` |
| Mesa de dos tambores sin tornillos (ADR-0012) | Implementado: la estructura se calcula desde el ensamble (`buildReelsStructure`): piso y cubierta doble de MDF de 5,5 mm y paredes de acrílico transparente de 3 mm atrapadas en ranuras del MDF (una prueba recorre las aristas: ninguna pieza se encima y entre acrílicos solo queda su holgura de 0,1 mm), tapa trasera de acrílico con cuñas, cuatro patas de hule bajo el piso (sin marcarlas: el láser marca la cara de adentro), torres de los motores, marco y topes de la fuente, tapas y bridas de acrílico, ventana de acrílico negro y piezas de prueba. 16 piezas impresas en PETG modeladas con manifold-3d y revisadas con `checkPrint`. `npm run fabricar` escribe DXF R12, SVG y PDF 1:1 por hoja, los STL, el README con los textos para los talleres y un ZIP en `public/fabricacion/tambores/`. Cantidades de taller (`quantities.ts`); los costos estimados, en privado (`private/costos/`). En el simulador, *Ensamble sin tornillos* tiene 12 pasos con explosión (`?ensamble=N&explosion=x`). La página de compras tiene la pestaña *Taller*. Versión con piso, cubierta y torres de acrílico de 5 mm y separador I19 bajo la copa, o de 6 mm con calzas I17/I18 (ADR-0020, `--base=acrilico [--espesor=]`, `?base=acrilico`); ranuras con holgura de 1 mm a lo largo y 0,3/0,2 mm a lo ancho | `src/mech/structure.ts`, `src/fabricate/printed.ts`, `src/fabricate/quantities.ts`, `src/fabricate/shops.ts`, `scripts/fabricar.mjs`, `structure.test.ts`, `printed.test.ts`, `capturas/tambores-ensamble*.png` |
| Comentarios sobre las piezas (ADR-0014) | Implementado: con una pieza seleccionada, *Comentar esta pieza* abre un issue de GitHub ya escrito (pieza, tipo, paso del ensamble y enlace a la vista). El visor lee los issues con la API pública y los muestra sobre su pieza: panel de la pieza, insignia en el navegador, paso del ensamble y grupo *Comentarios* del panel lateral, con sus respuestas. Sin servidor: el hilo vive en GitHub | `src/feedback/issues.ts`, `src/ui/sim/feedback.ts`, `issues.test.ts`, `capturas/tambores-comentarios.png` |
| Conexiones y prueba de la electrónica (ADR-0015) | Implementado: `electronica.html`, abierto desde el paso 2 del ensamble. Diez pasos para cablear en banco y probar por partes (fuente, reguladores, ESP32, cada motor, sensores I2C, sensor de marcas, driver del LED y LED), con cada pieza en su agujero de la protoboard y cada cable de punta a punta. El banco en 3D usa las piezas del catálogo; cada pieza muestra sus datos eléctricos y con qué se une cada pin. Una prueba compara el montaje con el esquema, con los rieles de la protoboard enteros o partidos. Programa de prueba para el ESP32 que compila con `arduino-cli`. Segundo montaje en `electronica.html?prueba=motores` (ADR-0018): la prueba de los dos motores con la LILYGO T7-S3 y transistores 2N4401, en cuatro pasos y con su propio programa. Sin probar todavía en la mesa real | `src/elec/wiring.ts`, `bench.ts`, `page.ts`, `wiring.test.ts`, `public/electronica/prueba-banco/`, `public/electronica/prueba-motores-t7s3/` |
| Bitácora en el repositorio (ADR-0016) | Implementado y corriendo en GitHub desde el 22-nov-2026 (falta estrenar las fotos): `bitacora/bitacora.json` guarda cada issue con sus respuestas y las fotos de `bitacora/fotos/` (ligadas por el número de su nombre). Lo escribe `npm run bitacora` y una acción de GitHub después de cada push, que además pone cada foto nueva en su issue. El visor lee primero ese archivo y encima lo que diga GitHub; muestra las fotos junto al comentario | `scripts/bitacora.mjs`, `.github/workflows/bitacora.yml`, `src/feedback/issues.ts`, `issues.test.ts` |
| Espacio interior del loop | Implementado: `interiorClearance` mide fondo y ancho reales dentro del loop y `deriveProject` marca error si la linterna o el tambor no caben | `src/mech/path.ts`, `project.test.ts` |
| Pruebas y capturas | 154 pruebas en verde; `npm run captura` produce las vistas sin errores de consola | `npm test`, `capturas/report.json` |

## Decisiones tomadas (ADR en docs/adr)

**Dos tambores con la mano (5-nov-2026, ADR-0011):** el cliente pidió el 4-nov-2026 cambiar el loop por dos tambores
con motor; la película va y viene y la mano sobre el sensor de cada tambor la jala hacia él. Eric avisó el 5-nov-2026
que se construye. Propuesta en Claude Docs: https://claude.ai/artifact/B3RKM3CKqwqeYmCrSBghfK. Las seis decisiones del
cliente seguían sin marcar: el simulador toma lo recomendado y las deja como opciones del programa. `?demo=tambores`
(con `&mano=1&cm=15`) y `compras.html?demo=tambores`. Lista generada en `docs/COMPRAS-TAMBORES.md`.

**Estructura sin tornillos (5-nov-2026, ADR-0012):** Eric pidió armar la mesa de dos tambores a mano, sin tornillos,
con piezas cortadas con láser que encajan por ranuras. También pidió los textos para pedírsela al taller y a quien
imprima, los archivos de impresión y precios aproximados de lo que no tenía precio. Luego pidió que la caja no fuera
toda de MDF: piso y cubierta de MDF de 5,5 mm (el «de 6» de México) y paredes de acrílico transparente de 3 mm, para
que se vean los circuitos. Las paredes quedan atrapadas en ranuras del MDF y la tapa trasera lleva cuñas. Cada motor se para en una torre que lleva el segundo 608. Las
piezas que giran o sostienen son de PETG, entre bridas de acrílico. El único tornillo es el prisionero de cada cople.
Los archivos y el README para los talleres se generan con `npm run fabricar` (`docs/FABRICACION-TAMBORES.md`). La lista
de compras lleva los trabajos de taller y la película por cotizar (9-nov-2026: los proveedores ven el sitio, así que
los estimados viven en `private/costos/` y en una página privada). La mesa pasa a 394 × 268 × 125 mm.

**Compra de la electrónica (13-nov-2026):** con las piezas ya cortadas e impresas, Eric armó el carrito de UNIT y la
lista quedó con lo que hay. La UE-120-24 se agotó y la de 25 A no cabe; va la Mean Well LRS-150F-24 (159 × 97 × 30 mm),
de pie en el mismo hueco y pegada al piso con cinta doble cara, porque los topes se cortaron para una de 199 mm (una
prueba revisa que quepa sin mover el marco ni los topes). El S8050 de UNIT era de montaje superficial: va el 2N3904 en
TO-92. La tira de pines, en escuadra. Las resistencias, de 1/2 W. La varilla, de acero 1045 sin cromar de 60 cm. Los
608 se piden en Amazon. El cable dúplex de 18 AWG, el fusible, los cinchos y la cinta son de Steren. El ESP32, la protoboard y
los jumpers ya los tenía Eric; la placa de expansión queda como opcional.

**Pedido de UNIT revisado (23-nov-2026):** Eric mandó las capturas de lo que pidió. En la captura la fuente se leía como
LRS-150-24 (con selector de 115 / 230 V), pero la etiqueta de la que llegó dice LRS-150F-24, de entrada automática
(foto del 24-nov-2026): no hay selector que mover y la lista y el visor siguen con la LRS-150F-24 (issue #13, cerrado). No vienen los 2N3904 (issue #14) y solo hay tres
resistencias de 1 kΩ (issue #9). Faltan también los jumpers macho-hembra (la lista apunta ahora a los de 30 cm de la misma
ficha que los hembra-hembra) y el cable de 18 AWG de Steren, que sube a 4 m: son 18 tramos. La lista suma un arco con
segueta para cortar la varilla. Eric ya tiene la lente, los dos VL53L4CD y la impresión que faltaba (issue #1, cerrado).
Del fusible, los cinchos y la cinta de Steren no hay confirmación.
La lente es una Yongnuo YN50mm F1.8N de montura Nikon F: las tiendas le dan Ø74 mm y la cuna I13 se imprimió para Ø64
(issue #15, falta medirla). La lista suma además soldadura, una lima y dos prensas; los 608 ya están en el taller.

**Cuna de la lente y prueba de motores (24-nov-2026):** la cuna I13 se rehízo para la Yongnuo YN50mm F1.8N (ADR-0017):
una V de 90° bajo el cuerpo fijo de la lente, calculada para 72 mm supuestos, un talón contra la pared de acrílico y las
espigas al tope de adelante de sus ranuras. El archivo está en `impresion-3d/reposicion/I13-cuna-lente-1-pieza.stl`; con
la medida real se regenera con `npm run fabricar -- --lente=<mm> --faltan=I13:1`. Falta imprimirla y probarla con la
lente (issue #15). Para probar los motores con la LILYGO T7-S3 que Eric tiene a la mano hay un programa aparte,
`public/electronica/prueba-motores-t7s3/` (pines 14 y 13 para el motor 1, 12 y 7 para el motor 2). Compila; falta correrlo.

**Transistores 2N4401 y prueba de motores en el visor (24-nov-2026, ADR-0018):** Eric compró en Steren transistores
2N4401, que tienen las mismas patas E-B-C que el 2N3904 previsto: el visor, el modelo y la lista de compras ya los
nombran (issue #14). El visor de conexiones tiene un segundo montaje, `electronica.html?prueba=motores`: cuatro pasos
para girar un motor y después los dos con la T7-S3, con un transistor en cada señal, los 5 V del USB de la placa en
PUL+ y DIR+ y los drivers en 1,00 A. Resistencias y transistores van en los agujeros del montaje completo. Una prueba
revisa que el montaje arme su esquema y que el programa use los mismos pines. Falta probarlo en la mesa, y que Eric
decida si la T7-S3 será la placa de la obra: el montaje completo sigue con el ESP32 DevKitC.
Ese mismo día Eric reportó que con la T7-S3 y los transistores no funcionó nada (sin más detalle) y pidió probar con
un Arduino de 5 V y sin transistores: hay un tercer programa, `public/electronica/prueba-motores-arduino/` (pines 2 y 3
para el motor 1, 4 y 5 para el motor 2, directo a PUL+ y DIR+, con GND a PUL− y DIR−). Compila para Uno, Nano y Mega;
El visor no dibuja esta conexión. Con el Arduino Uno tampoco se movió el motor. En las fotos de Eric el cableado
coincide con el programa (2 a PUL+, 3 a DIR+, los dos GND a PUL− y DIR−, ENA libre, interruptores en 1,00 A y 3200
pulsos, 24 V medidos), así que la causa sigue sin encontrarse: falta saber si el eje queda frenado, de qué color está
el LED del driver y si los pares de bobinas del cable del motor son azul con rojo y verde con negro, como están
conectados. Para separar la falla, el programa ahora mueve los dos motores solo al arrancar, enciende el LED «L»
mientras manda pulsos y tiene el comando `v`, que deja las salidas en 5 V para medirlas en los bornes del driver.
Como Eric prueba con un solo motor y le sirvió el LED, hay un cuarto programa, `public/electronica/prueba-un-motor-arduino/`
(solo pines 2 y 3): repite la vuelta cada 3 s sin monitor serie, y el LED «L» destella en espera y queda fijo mientras
salen pulsos. Compila para Uno, Nano y Mega. Con él tampoco giró el motor, y Eric dejó los motores en pausa para probar
el LED con el mismo Arduino: `public/electronica/prueba-led-arduino/` (pin 8 a LIN del IR2101 y GND a la tierra del
circuito; lo demás, como los pasos 2, 8 y 9 del visor, sin ESP32 ni regulador de 5 V). Trae los comandos `g` y `l` de
la prueba de banco, repite solo los destellos y usa el LED «L» igual. Compila para Uno, Nano y Mega; falta correrlo.
El 25-nov Eric dejó la prueba del LED en espera y volvió al motor 1. Lo siguiente es medir con el multímetro, con la
fuente desenchufada y en las puntas que entran a los bornes del driver, qué cables del motor forman cada bobina (unos
2 Ω): el cable trae el orden negro, rojo, verde, azul, y si los pares resultan negro con rojo y verde con azul, la
conexión actual (azul y rojo en A, verde y negro en B) cruza las bobinas y explica que nada se mueva con ningún
controlador. Después, con 24 V y sin Arduino, el eje debe quedar frenado.
Antes de medir las bobinas apareció el síntoma que faltaba: con la fuente encendida, Eric no ve ningún LED encendido en
el driver, y el verde (PWR) debe quedar fijo siempre que le llegan los 24 V. Sin él, el driver está apagado y eso
explica que nada se mueva. En sus fotos la polaridad está bien en los dos extremos (rojo de +V de la fuente a +V del
driver, negro de −V a GND), así que primero se miden los 24 V en los tornillos +V y GND del propio driver: si llegan y
no hay LED, el driver no sirve y se prueba con el otro; si no llegan, el cable o el conector verde no hacen contacto.
**Resuelto el 25-nov-2026:** era el driver. Con el otro DM542 encendió el LED y el motor giró con el Arduino Uno y
`prueba-un-motor-arduino/`. Queda un solo DM542 que sirve y la mesa necesita dos: cada tambor lleva su motor con
velocidad propia (el que suelta se corrige con el brazo tensor, ADR-0011). Con los dos motores en un mismo driver
girarían idénticos y, a media película, sobrarían unos 6 a 7 cm de película floja, más de lo que absorbe el brazo.
Falta reponer un DM542 (o reclamarlo en garantía) y repetir la prueba del segundo motor con el driver bueno.
Todo quedó en el ADR-0019, con el orden de diagnóstico para cuando un motor no se mueve.
Para probar las velocidades de la obra con el motor que ya gira hay un quinto programa,
`public/electronica/prueba-velocidad-arduino/` (mismos pines 2 y 3). Recorre 6, 15, 24 y 30 fps (40, 100, 160 y
200 rpm del núcleo, 9 cuadros por vuelta) con la rampa de 2 m/s². En cada una da 3 vueltas, regresa y mide el ritmo
real de pulsos en el tramo constante. Comandos: `f fps [vueltas]`, `c fps` (sin parar, para escuchar el motor) y `m`
(de 30 a 40 fps, para ver el margen sin carga). Compila para Uno, Nano y Mega; falta correrlo.
Para comparar cómo se siente la mano con cada sensor hay dos programas gemelos, `public/electronica/prueba-mano-vl53l0x/`
(el de UNIT, VIN a 5V) y `public/electronica/prueba-mano-vl53l4cd/` (el de SparkFun, a 3.3V y sin las resistencias
internas del Arduino en SDA y SCL). Usan las bibliotecas de Pololu y solo difieren en el sensor: 50 lecturas por
segundo y desde 3 cm el de UNIT; 100 por segundo y desde 1 mm el de SparkFun. Copian el modelo (tabla de 35 cm a
3 cm, filtro de 60 ms, 150 ms de espera, rampa de 2 m/s²) y al quitar la mano frenan hasta quedar en un cuadro. El
pulso pasa al pin 10 (12 en el Mega): lo genera el Timer1, así que leer el sensor no le quita ritmo al motor.
Comandos: `e` (3 s de lecturas con la mano quieta: lecturas por segundo, promedio, ruido y perdidas), `g` (números
para el Serial Plotter) y `d` (sentido). La rampa y el paro en el cuadro se simularon en la computadora; compilan
para Uno, Nano y Mega, y falta correrlos.
**28-nov-2026:** Eric los corrió con los SparkFun: sin mano el motor a veces avanzaba un poco, y pasando los 35 cm
hacía cosas raras. Las causas fueron dos:
- **Un error mío.** «ahora» se tomaba antes de leer el sensor y la marca de la mano después. Si el milisegundo cambiaba
  en medio, la resta sin signo daba un número enorme y una sola lectura suelta saltaba la espera de 150 ms.
- **El VL53L4CD es laxo de fábrica:** da por buena una lectura con sigma de hasta 40 mm.

En la mesa simulada, la lógica del 25-nov arrancó sola 8 veces en 20 s de lecturas fantasma; la corregida, ninguna.
Los dos programas de un sensor ahora:
- restan los tiempos con signo;
- en el SparkFun piden sigma de 15 mm o menos y leen cada 20 ms;
- usan la mediana de 3 lecturas;
- toman la película con la mano a 35 cm, durante 150 ms y en al menos 5 lecturas;
- la sueltan al pasar de 40 cm o tras 100 ms sin verla (histéresis).

Con esas mismas reglas hay un programa nuevo, `public/electronica/prueba-tambores-arduino/`: dos motores, dos
SparkFun y la película de 5 s simulada.
- **Película:** grosor 0,217 mm, colas del modelo y 120 cuadros. Cada motor sigue los pulsos que pide su tambor según
  la película enrollada: a 24 fps, de 151 a 160 rpm.
- **Comportamiento:** frena al final con el último cuadro centrado, se detiene en un cuadro y manda la primera mano.
- **Pulsos:** el Timer1 lleva un canal por motor (pines 10 y 9, DIR en 3 y 5).
- **Sensores:** el SHUT del sensor 2 va al pin 4 (el sensor 1 pasa a 0x2A). Al arrancar calibra 3 s sin manos e ignora
  los reflejos que se repiten.
- **Comandos:** `1` y `2` dan una vuelta de prueba de cada motor; `v` muestra las lecturas crudas.

Se probó en la computadora con el `.ino` compilado tal cual, junto a un Timer1 y sensores simulados:
- los pulsos que contaría cada driver coinciden con los del programa;
- se detiene exacto en el cuadro, incluido el 120;
- ningún pulso se corta al cambiar de sentido.

No se ha corrido en la mesa. Falta llevar la histéresis y la tolerancia a huecos al modelo (`ReelController`).

**28-nov-2026, más tarde:** un motor que giraba empezó a vibrar. Eric sospecha del orden de los cables y pidió probar
sin reconectar nada. Hay dos programas nuevos con los pines de `prueba-tambores` (10/3 y 9/5), sin sensores:
- `public/electronica/prueba-velocidad-tambores-arduino/`: cada motor por separado, primero una vuelta lenta de ida y
  regreso a 20 rpm y luego 6, 15, 24 y 30 fps con la rampa; al final, los dos juntos. Cada prueba termina exacta en la
  marca del eje.
  - Si vibra ya en la vuelta lenta, son los cables de las bobinas o el driver.
  - Si solo falla a 24 o 30 fps, le falta fuerza.
  - Comandos: `1`, `2` y `d` (elegir motor), `f`, `c`, `m` (margen hasta 40 fps), `a` (la rampa) y `v` (multímetro).
- `public/electronica/prueba-manos-simuladas-arduino/`: el modelo de `prueba-tambores` con un guion en vez de sensores
  (mano 1 y mano 2 a 35, 15 y 3 cm, y las dos juntas), para revisar el sentido de giro. Con la mano 1 los dos ejes
  giran en sentido horario vistos desde arriba; con la mano 2, antihorario (ADR-0019). Los comandos `1 cm [s]` y
  `2 cm [s]` ponen una mano a mano.

En la simulación de los motores apareció un defecto del modelo: al frenar a un cuadro, la película llegaba con
velocidad, se pasaba del cuadro casi 2 mm y regresaba, y el motor daba un tirón de unos 20 pulsos hacia atrás.
`prueba-tambores` y `prueba-manos-simuladas` ya frenan con la distancia que quedará después de cada paso, y ahí se
detienen sin regresar. Falta el mismo cambio en `ReelController`: con los pasos de 16 ms del visor se pasa hasta 14 mm.
Los dos programas compilan para Uno, Nano y Mega, y no se han corrido en la mesa.
Eric los probó el mismo día: los dos motores ya giran en el mismo sentido. Sigue poniendo la estructura con los cables
de los sensores. Para revisarlos ahí está `public/electronica/prueba-sensores-arduino/`, que lee los cuatro a la vez:
- las dos manos;
- el AS5600 del brazo tensor: ángulo, imán y cero;
- el F249: tapado o libre, la cuenta de marcas y los rebotes.

La prueba con película queda para después. El AS5600 no marca el final de la película: mide el brazo tensor. Los extremos salen de contar cuadros. Falta
decidir cómo encuentra la obra el cuadro 1 al encender (ADR-0011 lo deja sin modelar). Lo propuesto es buscar despacio la
cola transparente con el sensor de marcas, con el AS5600 como paro de seguridad si la película se tensa de más.

Eric probó los sensores con `prueba-sensores-arduino` y pasó al LED de 10 W. Preguntó si hace falta el IR2101, porque
antes había encendido LEDs solo con un MOSFET. Con el Arduino no hace falta: el IRLZ44N es de nivel lógico y con 5 V en la
compuerta da sus 25 mΩ. `public/electronica/prueba-led-arduino/` va ahora sin IR2101 ni regulador de 12 V. El pin 8 va a
la compuerta por 220 Ω, con 10 kΩ de la compuerta a tierra; el LED va con su resistencia de 3,3 Ω entre los 24 V con
fusible y el drenador. El IR2101 queda en el diseño solo si la placa final es de 3,3 V (ADR-0019). Compila para Uno,
Nano y Mega. Eric lo probó el mismo día: el LED enciende solo con el MOSFET, pero da poca luz. Es lo esperado: con
destellos de 100 µs a 24 por segundo hay luz el 0,24 % del tiempo (el diseño pide 0,28 %, ADR-0011). Aunque cada destello
lleva 4 veces la corriente nominal, el ojo ve en promedio cerca del 1 % de la luz del LED encendido fijo. Para revisar
que el destello lleve sus 3,6 A, el programa trae el comando `m`: 200 destellos por segundo y el multímetro en la
resistencia de 3,3 Ω (unos 245 mV). Cuánta luz da de verdad se sabrá proyectando con la lente y la película en la
oscuridad. Si falta luz, la palanca principal es alargar el destello: el criterio de 0,1 mm de borrón en la película
da unos 3 mm en una imagen de 1 m, y con 0,3 mm habría tres veces más luz.

**Base de acrílico y holguras (30-nov-2026, ADR-0020):** al armar la mesa de MDF, paredes y torres entraron en el piso
y la cubierta a martillazos y casi no salen. Cada ranura medía justo el espesor nominal y el largo de su pestaña, y los
materiales reales son un poco más gruesos. Desde ahora las ranuras son 1 mm más largas que su pestaña y 0,3 mm más
anchas en acrílico (0,2 en MDF).

Eric va a cortar en acrílico transparente solo piso, cubierta y torres, y eligió 5 mm. La versión de acrílico conserva
las paredes, la tapa trasera, las tapas, las bridas y todas las piezas impresas del MDF:
- el alto de adentro sigue en 108,5 mm y la mesa baja a 123,5;
- un separador impreso de 1 mm (I19) baja la copa del pivote, para que el brazo tensor quede a la altura de la película;
- los tambores quedan 0,5 mm más arriba, dentro del margen de sus bridas;
- las pestañas de arriba de las paredes y de la tapa trasera se liman 1 mm, porque asomarían sobre la cubierta de 10 mm;
- los 608 y los ejes de las guías entran deslizantes con epóxico;
- la torre se arma completa antes de bajarla;
- la cubierta se pega con cemento para acrílico.

Con 6 mm (`--espesor=6`) también sirve, con dos calzas (I17 e I18) en lugar del separador. `npm run fabricar -- --base=acrilico`
escribe `public/fabricacion/tambores-acrilico/`: 13 piezas en una hoja, el marco, los topes y las cuñas aparte como
opcionales (sus ranuras aceptan los de MDF), y el separador. Los tramos de varilla ya cortados sirven. El visor la muestra
con `?base=acrilico` o con el selector del ensamble. El paquete de MDF se regeneró con las holguras nuevas. El de acrílico
se publicó en el sitio el 30-nov-2026 para que el taller baje el ZIP. El de 6 mm queda al lado
(`fabricacion/tambores-acrilico-6mm/`), y el selector del ensamble cambia entre MDF, acrílico de 5 y acrílico de 6.

La simulación con las manos estaba, pero en el ensamble no hay película ni manos y sus controles quedaban abajo del panel. Ahora
«▶ Simular con las manos» (o la vista «Manos») cierra el ensamble, y cada mano se arrastra en el modelo sobre su tambor. Un
letrero dice qué lee cada sensor y qué hace la película. Probado con el puntero: a 16 cm la película va a 23 fps, a 9 cm a
27, y al quitar la mano se queda en un cuadro. Nada de la versión de acrílico se ha cortado ni armado.

**Armado y reposición de impresas (17-nov-2026):** al armar faltaba al menos un núcleo de tambor. El servicio de
impresión imprimió una copia de cada STL sin ver las cantidades. Desde ahora cada STL trae todas las copias de su pieza,
acomodadas en una cama de 220 mm, y el nombre dice cuántas trae (`I01-nucleo-tambor-2-piezas.stl`; 28 piezas en 16
archivos). `npm run fabricar -- --faltan=una-de-cada` (o `--faltan=I01:1,I08:3`) arma `impresion-3d/reposicion/` y
`mesa-tambores-reposicion.zip` con solo lo que falta.

En el simulador, la vista explosionada separa por capas: cada pieza se aparta de aquella en la que se apoya. Tambores,
guías y rodillo tensor se desarman a lo largo de su eje en rondana, 608, bridas, cuerpo y tapón. También se desarman el
eje del pivote, la tapa del imán, el imán, las espigas I16 y el brazo del F249. Cada paso marca en color lo que no se
corta ni se imprime: epóxico, cianoacrilato, cola blanca, cinta de gel, cinchos, rondanas, silicón y liga. El panel
explica dónde va cada uno y da cuántas piezas entran de cada código.

Las bridas A06–A09 se dibujaban dos veces y la del rodillo tensor no giraba con él; ahora van dentro de su tambor o
rodillo.

**Motor antes que su torre y largos de la varilla (22-nov-2026):** al armar, Eric encontró que el motor no entra en la
torre ya puesta. El collar E05 queda 21 mm arriba del piso y el conector del motor, a 4–10 mm, sobresale 6 mm del
cuerpo, así que no pasa por el hueco de 42,6 mm. El paso 2 ahora para el motor primero, con el cople ya puesto a 10 mm
de su cara y el conector al frente, y baja la torre armada sobre él (E04 y E05 pasan al paso 2). Los largos de la
varilla salen del ensamble (`shaftCuts`): 2 × 98,5, 2 × 67,5, 60,5 y 40 mm. La lista decía 100, 70, 65 y 40, y el del
rodillo tensor de 65 habría rozado la contracubierta. El paso 1 incluye cortar la varilla.

**Comentarios como issues (22-nov-2026, ADR-0014):** Eric pidió comentar las piezas desde el visor y que eso abra un
issue en GitHub, para documentar qué falla al armar y cómo se resuelve. Los issues #1 a #8 de `ericmargay/praxiboscopic`
recogen lo del armado hasta hoy: impresas que faltaron (#1), explosión (#2, cerrado), consumibles (#3, cerrado), encajes
de MDF muy apretados (#4), el motor que no entra con la torre puesta (#5), largos de la varilla (#6), LED al disipador
(#7) y silicón y liga fuera de la lista (#8). En el taller, las torres entraron a martillo y ya no salieron, así que
Eric cortó una muesca en cada collar E05 para pasar el conector. Falta dibujar esa muesca en los archivos de corte y
decidir la holgura de los encajes de MDF con MDF.

**Conexiones y prueba de la electrónica (22-nov-2026, ADR-0015):** con los motores en sus torres, Eric pidió probar la
electrónica antes de seguir y un visor con los pasos de las conexiones. `electronica.html` trae diez pasos, cada uno
con su prueba, y el programa `prueba-banco.ino` para el ESP32. Al escribir el circuito pin por pin cambió: el sensor de
marcas F249 va a 3,3 V (a 5 V su salida dañaría el GPIO34), los 12 V ya no comparten riel con los 5 V, y la lista de
compras lleva cinco resistencias de 1 kΩ en lugar de tres (la mesa usa cuatro). Queda por ver en banco si el fusible
rápido de 500 mA aguanta la carga de los tres capacitores al encender. Nada de esto se ha probado en la mesa real.

**Bitácora en el repositorio (22-nov-2026, ADR-0016):** Eric pidió un archivo de base de datos compartido en el
repositorio, que se actualice con cada push, y subir ahí las fotos de los issues. `bitacora/bitacora.json` lo escribe
`scripts/bitacora.mjs`; la acción `.github/workflows/bitacora.yml` lo corre en GitHub y pone cada foto nueva en su
issue. Se estrenó ese mismo día: corrió con el primer push y al responder y cerrar issues, y guardó el archivo con un
commit propio. Los avisos de issues solo la disparan desde `master`, así que el trabajo pasó a `master`. Antes de cada
push hay que traer sus commits (`git pull --rebase`). Falta estrenar las fotos.

**La película sigue laminada (5-nov-2026, ADR-0013):** Eric preguntó por una laca en aerosol en lugar del laminado en
frío. Se investigó con fuentes y se descartó. Corre o vela la tinta inkjet, no pega bien al PET sin lijar, se pega a sí
misma en el tambor (blocking), deja piel de naranja y polvo que se ven a 19× y no une los empalmes. Queda solo para
arte pintado a mano, con márgenes enmascarados, 7 días de curado y el protocolo de prueba de banco del ADR.

**Primer prototipo (2-nov-2026, decidido con Eric):** LED, un motor, sin bandas, sin perforaciones. Ver `docs/COMPRAS-ELECTRONICA.md`. El tambor de referencia no es de ranuras; parece el de espejos y aún no está modelado.

**Película laminada y festón (3-nov-2026, ADR-0010):** idea de Eric, que piensa comprar un rollo de 5 m. Base de
calibre 5 más laminado en frío brillante de 75–80 µm (0,217 mm en total) sobre la tinta. El video de 5 s a 24 fps va en
festón de 7 rodillos: mesa de rodillos de 520 × 656 mm y base de unos 544 × 680 mm, el 30 % del rectángulo. Es lo que
carga la biblioteca por omisión; `?pelicula=sencilla` vuelve al rectángulo. Grosor total recomendado: de 0,2 a 0,3 mm.
Desde el 4-nov-2026 el sitio va con el video, a pedido de Eric (`npm run publicar -- --con-videos`):
`?video=cried-out&segundos=5&fps=24&section=mechanical`. `?demo=laminada` muestra la misma máquina con la pelota repetida
5 veces, sin el video (`laminatedDemoProject`, capturas `laminada.png` y `laminada-top.png`).

**Video de 5 s a 24 fps sin rozar la tinta (3-nov-2026, ADR-0009):** 120 fotogramas de los 217 cuadros, 4,32 m de película en el rectángulo de 4 rodillos (base 1288 × 972 mm). Los rodillos y la ventana tocan solo la cara de la lámpara; la tinta va hacia la lente. Misma lista de compras que el prototipo de 4 rodillos. PDF y MP4 en `impresion/cried-out-5s-24fps-*`.

**Video de 10 s (3-nov-2026, ADR-0008):** «Cried Out» (217 cuadros) a 21,7 fps, película de 7,81 m en festón de 11 rodillos, impresión en carta con perfil sRGB. Brillo estimado bajo (0,3 cd/m² a 1 m): probar en oscuridad y con la pantalla a ~0,6 m. El festón toca la tinta con 4 rodillos: lo reemplaza ADR-0009.

**Ensamble (2-nov-2026, ADR-0007):** rodillos Ø103,1 mm juntos a 160 rpm, base cerrada con la potencia dentro, caja de control encima con protoboard y ESP32, sensor colgado sobre el borde superior. Tema claro en toda la app.

0001 obra sobre OMEGA · 0002 convención física de la banda (imagen derecha, s = φ − σ) · 0003 muestreo semiabierto y
loop · 0004 caché incremental por hash · 0005 modelo de exposición · 0006 LED por defecto, tambor como alternativa ·
0007 ensamble compacto y electrónica dentro y encima de la obra · 0008 película de 10 s en festón y video como fuente ·
0009 la tinta no toca nada: recorrido convexo y video de 5 s a 24 fps · 0010 película laminada: la tinta va cubierta y
vuelve el festón · 0011 dos tambores: la película va y viene con la mano · 0012 la mesa de dos tambores se corta con
láser y se arma sin tornillos · 0013 la película sigue laminada: la laca en aerosol no la sustituye · 0014 los
comentarios sobre las piezas son issues de GitHub · 0015 la electrónica se cablea y se prueba en banco, con un visor
de conexiones · 0016 la bitácora es un archivo del repositorio que se reescribe con cada push.

## Qué está a medias

- **Editor**: la selección múltiple y la transformación de grupos completos no existen (un elemento a la vez); los
  trazados Bézier se crean pero no se editan vértice a vértice después; no hay deshacer/rehacer (el proyecto se guarda
  en `localStorage` y se puede exportar).
- **Vista 3D del estudio**: los elementos `model3d` se renderizan en los fotogramas, pero no hay un viewport 3D
  navegable dentro del estudio (sí lo hay en Mechanical Simulation).
- **Perfiles de color**: se declaran (nombre ICC) pero el navegador no gestiona color al exportar; los PDF salen en
  sRGB sin perfil embebido.
- **Tambor**: la fotometría usa la ranura como fracción de la periferia (sin difracción ni penumbra). El motor del
  tambor es independiente (NEMA 17 pancake) y gira al ritmo del tambor; no se modela aún una transmisión común con el
  motor de transporte (engranes o correa con relación fija), que eliminaría la deriva por diseño.
- **Correa GT2**: con reducción ≠ 1 el transporte la calcula, pero la escena ya no la dibuja (solo acoplamiento directo).
- **Visor de CAD**: no se pueden mover piezas con el ratón (no hay gizmo de transformación ni restricciones) ni hay
  cortes. La vista explosionada y el ensamble paso a paso existen solo para la mesa de dos tambores. Los cables siguen
  rutas aproximadas.
- **Piezas impresas en la escena**: la escena las dibuja con primitivas a las mismas medidas; los STL (manifold) tienen
  el detalle real (asientos, broches, ranuras).
- **Medidas aproximadas** (marcadas en el catálogo): fuente de 24 V, resistencia de aluminio, placa de expansión, base del LED,
  sensor F249. Confirmarlas con la pieza en mano.
- **Dos tambores**: el brazo tensor de la escena solo se abre un poco al acelerar (no hay dinámica de la tensión); no se
  modela la búsqueda del extremo al encender ni la variante de exhibición con la película alrededor de la mesa.
- **BOM**: los precios 🟢 de UNIT vienen de capturas o del buscador; los de placa de expansión, kit de protoboard, jumpers,
  disipador, separadores y cable son 🟡 estimados (la tienda bloquea el acceso automático).

## Qué falta

- Importar escenas 3D completas (solo modelos glTF individuales por elemento).
- Un servicio de IA real detrás de `RemoteAiEngine` (la interfaz, la configuración y la validación del documento
  devuelto ya existen).
- Tambor de espejos del Théâtre Optique, la referencia real del dispositivo.
- Medir en banco: flujo del LED pulsado, fricción de los 608, disparo del sensor con la tinta real y parpadeo a 24 Hz.
- Dos tambores: escribir el programa del ESP32 que `ReelController` ya modela, y medir en banco la tensión al invertir,
  la mano con el VL53L4CD, los pulsos de 463 µs a 6 fps y el cuadro fijo a 200 Hz.
- Captura de vídeo (WebM) de la proyección.
- Dos tambores, taller:
  - Cotizar con los textos de `docs/FABRICACION-TAMBORES.md` y comparar con el rango estimado.
  - Medir el espesor real del MDF y del acrílico y cortar primero las piezas de prueba (E10, E11, A10, A11). Si no
    miden 5,5 y 3 mm: `npm run fabricar -- --mdf=… --acrilico=…`.
  - Confirmar con la pieza en mano el diámetro del barril de la lente (`--lente=`).
  - Probar en banco el collar del motor, el ajuste de los 608 y los broches.
- Planos de taller del loop: solo la mesa de dos tambores tiene archivos de corte e impresión.
