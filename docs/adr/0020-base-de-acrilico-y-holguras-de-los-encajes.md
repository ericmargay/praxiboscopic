# ADR-0020 · Piso, cubierta y torres de acrílico de 5 mm, y holgura en todos los encajes

**Contexto.** El 30-nov-2026 Eric pidió una versión sin MDF: va a mandar a cortar en acrílico transparente solo la base, el techo y las torres de los motores. Además encontró un problema al armar la de MDF.

- Las pestañas de las paredes y de las torres entraron en sus ranuras del piso y de la cubierta solo a martillazos, y casi no se pueden sacar.
- El modelo (ADR-0012) dibujaba cada ranura con el ancho nominal exacto de lo que recibe (5,5 mm de MDF, 3 mm de acrílico) y con el largo exacto de su pestaña. Los archivos ya traen el kerf compensado, así que eso fue lo que salió. El MDF y el acrílico reales miden un poco más que su nominal.
- Eric propuso dejarlas justas de ancho y con holgura a lo largo («no importa que tengamos huecos»), y aflojar también el ancho si conviene, sin que quede mal.

**Decisión.**

- **Las ranuras llevan holgura** (`SLOT_FIT` en `src/mech/structure.ts`):
  - 1 mm más largas que su pestaña, medio milímetro en cada punta. Los dientes de la cubierta y del piso que pasan por la tapa trasera salen medio milímetro más angostos de cada lado, también en el tramo que sobresale con la ventana de la cuña.
  - Más anchas que el espesor nominal: 0,3 mm en acrílico y 0,2 mm en MDF. El acrílico no se deja apretar: a presión se estrella.
  - La pieza de prueba E10 queda centrada en esa holgura, con ranuras 0,1 y 0,2 mm más angostas y más anchas, para comprobarla antes de cortar lo demás.
  - Se aplica también al MDF: su paquete se regeneró, aunque esa mesa ya está cortada.
- **La versión de acrílico** (`build: { base: 'acrilico' }` en el proyecto; `?base=acrilico` en el visor; `npm run fabricar -- --base=acrilico [--espesor=5]`). Primero se dibujó con 6 mm; el mismo 30-nov Eric la pidió de 5 mm y así se publicó. Con 6 mm sigue funcionando (`--espesor=6`), con las calzas de abajo.
  - Son de acrílico transparente el piso, las dos capas de la cubierta, los costados, los collares y las placas de las torres, y las piezas de prueba E10 y E11. El marco y los topes de la fuente y las cuñas (E07, E08 y E09) van en un archivo aparte, opcional: solo se cortan si los de MDF se rompen al desarmar. Las ranuras sirven para los dos.
  - Se conservan las paredes, la tapa trasera, las tapas, las bridas, la ventana y todas las piezas impresas, cortadas o impresas para el MDF de 5,5 mm. Por eso el alto de adentro sigue en 108,5 mm. Las pestañas de las paredes miden 5,5 mm abajo y 11 arriba. Con 5 mm (piso de 5, cubierta de 10) asoman 0,5 mm bajo el piso, que las patas libran, y 1 mm sobre la cubierta: las de arriba, también las de la tapa trasera, se liman 1 mm antes de armar. La mesa baja a 123,5 mm; con 6 mm sube a 126,5.
  - Las ranuras del marco y de los topes de la fuente y las ventanas de las cuñas van del ancho del MDF cuando el acrílico es más delgado: así entran también los de MDF.
  - Nada entra a presión. Los 608 van en barrenos de 22,1 mm con una gota de epóxico en la orilla, y los ejes de las guías en 8,0 mm con epóxico. Los barrenos de las espigas impresas crecen 0,2 mm y el hueco del motor pasa de 42,6 a 42,8 mm.
  - La torre se arma completa antes de bajarla sobre su motor: el acrílico no se abre como el MDF para meter la placa del 608. El 608 entra después por arriba.
  - Las dos capas de la cubierta se pegan con cemento para acrílico por capilaridad, no con cola blanca.
  - **La altura de la película.** Los tambores apoyan en el 608 de la capa de arriba. El brazo tensor apoya en el 608 de la copa, que cuelga bajo la cubierta; sus bridas tienen 1 mm de margen sobre la película.
    - Con 5 mm la cubierta es 1 mm más delgada. Un separador impreso I19 de 1 mm entre la copa y la contracubierta baja la copa a donde estaba, y con ella el 608, el brazo, el imán y el AS5600. Los tambores quedan 0,5 mm más arriba que con el MDF: cabe en el margen de sus bridas y nada los baja.
    - Con 6 mm la cubierta es 1 mm más gruesa. Dos rondanas impresas de Ø11,5 × Ø8,3 sobre la pista interior regresan todo a su altura: I17 de 0,5 mm, dos, bajo los tambores, e I18 de 1 mm bajo el brazo.
    - Todo se calcula con el espesor real; menos de 0,3 mm no lleva pieza. Con menos de 5 mm el ensamble marca un problema: los tambores subirían más de medio milímetro y su brida rozaría la película.
- **La varilla** con 5 mm: tambores 98 mm y guías 66,5; el rodillo tensor y el pivote no cambian. Los ya cortados para el MDF sirven:
  - el del tambor, si ya está pegado, queda 0,5 mm arriba del eje del motor en el cople, en lugar de 1;
  - al de la guía le sobra 1 mm, que queda abajo, dentro de la caja.

  Con 6 mm serían 99,5, 68,5 y 41 mm, y también sirven los cortados.
- **La simulación con las manos** queda a la vista en el visor 3D. Eric no la encontró porque en el ensamble no hay película ni manos y sus controles estaban abajo del panel.
  - «▶ Simular con las manos» y la vista «Manos» cierran el ensamble y dejan correr la película.
  - El grupo de las manos va arriba del panel.
  - En el modelo, cada mano se arrastra arriba y abajo sobre su tambor, y un clic la pone a 15 cm o la quita.
  - Un letrero sobre el modelo dice a cuántos centímetros está cada mano, cuál manda y qué hace la película.

**Consecuencias.**

- El paquete de acrílico de 5 mm está en `public/fabricacion/tambores-acrilico/`, y se publicó en el sitio el 30-nov-2026 para que el taller baje el ZIP. Lleva 13 piezas en una hoja de 90 × 60 cm, 7 opcionales en otra, y el separador I19 en STL. También está en `docs/FABRICACION-TAMBORES-ACRILICO.md`. El de 6 mm queda al lado, en `public/fabricacion/tambores-acrilico-6mm/`, y el de MDF sigue en `public/fabricacion/tambores/`, ya con las holguras nuevas. En el sitio están los tres: no se reemplazan, y el visor elige entre ellos en el ensamble.
- La copa del pivote (I05) se pega con epóxico a la contracubierta: si ya está pegada a la de MDF, hay que despegarla o imprimir otra para la de acrílico.
- La lista de compras sigue siendo la del MDF. Con la base de acrílico, el cemento para acrílico no está en la lista.
- Nada de esto se ha probado en la mesa. La holgura de 0,3 mm supone hojas cercanas a su nominal: si el acrílico «de 6» mide otra cosa, se regenera con `--espesor`. La E10 lo dice antes de cortar todo.
- No se sabe cuánto miden de verdad las paredes de 3 mm que ya están cortadas. Si pasan de 3,2 mm, conviene regenerar con `--acrilico=` antes de cortar.
