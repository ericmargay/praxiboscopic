# ADR-0017 · La cuna de la lente se rehace para la Yongnuo YN50mm F1.8N: apoyo en V y talón contra la pared

**Contexto.** El 23-nov-2026 Eric consiguió la lente: una Yongnuo YN50mm F1.8N de montura Nikon F. Las tiendas le dan Ø74 × 60 mm y 203 g. La cuna I13 ya impresa era para un barril liso de Ø64, con dos cunas redondas a 6 y a 30 mm de la montura. El 24-nov Eric pidió el archivo de la cuna nueva sin esperar a probar la vieja.

- El barril de esta lente no es liso (se ve en sus fotos; nadie lo ha medido): detrás de la montura se angosta, sigue un cuerpo fijo cilíndrico, donde dice YONGNUO, y al frente va el anillo de enfoque, que es lo más ancho. Las dos cunas viejas caían una en la parte angosta y otra en el borde del anillo.
- La cuna vieja solo tocaba el canto de la cubierta, de 11 mm, porque las paredes de acrílico van 8 mm adentro. Con las espigas a media ranura nada detenía el peso de la lente: la cuna habría cabeceado hacia el frente.

**Decisión.** La cuna I13 se rehace así (`src/fabricate/printed.ts`; los datos de la lente, en `LENS_YN50` de `src/mech/assembly.ts`):

- **Una V de 90°** bajo el cuerpo fijo, de 9 a 25 mm de la cara de la montura. Está calculada para un cuerpo de 72 mm, que es una suposición. Una V centra cualquier diámetro.
- **Un talón** que llega a la pared de acrílico, y las dos **espigas al tope de adelante** de sus ranuras. Entre los dos sostienen la lente. La cuna ya no se corre para enfocar: se enfoca con el anillo de la lente, en MF, y para el ajuste grueso la lente se corre sobre la V.
- **Un cincho** por dos muescas sujeta la lente por su cuerpo fijo. El anillo de enfoque queda libre.
- Toda la pieza mide 80 mm de ancho: se imprime de lado y sin soportes.

**Consecuencias.**

- Si el cuerpo fijo no mide 72 mm, el eje de la lente sube o baja 0,7 mm por cada milímetro de diferencia: 1,4 mm con 70 o con 74. La imagen se corre unos centímetros en la pantalla y no pierde nitidez. Con la medida real se regenera: `npm run fabricar -- --lente=<mm> --faltan=I13:1`.
- La primera cuna, la de Ø64, ya no sirve.
- Las ranuras de la cubierta, ya cortadas, se quedan: ahora solo reciben las espigas.
- Una prueba (`src/fabricate/printed.test.ts`) revisa que el cuerpo asiente en el eje de la película con 70, 72 y 74 mm, que la lente no toque nada más, que el talón llegue a la pared y que las espigas entren.
- Falta verlo en la mesa: nada de esto se ha probado con la lente en la mano.
