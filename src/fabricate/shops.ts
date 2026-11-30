// Lo que se le pide a cada taller para fabricar la mesa de dos tambores (ADR-0012): el mensaje para cotizar el corte
// láser y el de impresión 3D, las tablas de piezas y el README del paquete (public/fabricacion/tambores). Es puro: lo
// usan la página de compras (sección «Fabricación») y scripts/fabricar.mjs, así que los dos dicen lo mismo.
import { SHEET_MATERIALS, sheetLabel, type ReelsStructure, type SheetMaterial } from '../mech/structure';
import { ACRYLIC_BASE_MM } from '../mech/assembly';
import type { LaserQuantities, PrintQuantities } from './quantities';
import { PETG_G_CM3, printedGrams, type PrintedPart } from './printed';

/** carpeta del paquete dentro de public/ (la sirve Vite y va al sitio) */
export const FAB_DIR = 'fabricacion/tambores';
/** prefijo de los archivos de corte por material */
export const LASER_PREFIX: Record<SheetMaterial, string> = { mdf: 'mesa-tambores-mdf-5.5mm', 'acrilico-base': 'mesa-tambores-acrilico-transparente-5mm', 'acrilico-3': 'mesa-tambores-acrilico-transparente-3mm', 'acrilico-negro-3': 'mesa-tambores-acrilico-negro-3mm' };
export const ZIP_NAME = 'mesa-tambores-taller.zip';

/** decimales con coma, como el resto de la obra */
const n1 = (x: number) => (Math.round(x * 10) / 10).toString().replace('.', ',');
const n2 = (x: number) => (Math.round(x * 100) / 100).toString().replace('.', ',');

/** «Archivo x-hoja-1» o «Archivos x-hoja-1 y -hoja-2» */
function sheetFiles(e: LaserQuantities | undefined, prefix: string): string {
  const n = e?.sheets ?? 1;
  return n === 1 ? `Archivo ${prefix}-hoja-1` : `Archivos ${prefix}-hoja-1 a -hoja-${n}`;
}

/** mensaje para cotizar el corte láser (WhatsApp o correo) */
export function laserRequestText(st: ReelsStructure, laser: LaserQuantities[]): string {
  const L = (m: SheetMaterial) => laser.find((x) => x.material === m);
  const mdf = L('mdf');
  const acr = L('acrilico-3');
  const blk = L('acrilico-negro-3');
  const t = st.mdfMm;
  const lines = [
    'Hola, buen día. Quiero cotizar un corte láser CO2 con material incluido, para recoger en CDMX.',
    '',
    `1) MDF de ${n1(t)} mm (el que venden como «de 6»): ${mdf?.pieces ?? 0} piezas (piso, cubierta en dos capas y piezas interiores) en ${mdf?.sheets ?? 0} hoja${mdf?.sheets === 1 ? '' : 's'} de 90 × 60 cm, unos ${Math.round(mdf?.cutM ?? 0)} m de corte. ${sheetFiles(mdf, LASER_PREFIX.mdf)}.`,
    `2) Acrílico transparente de ${n1(st.asm.base.acrT)} mm: ${acr?.pieces ?? 0} piezas en ${acr?.sheets ?? 0} hoja${acr?.sheets === 1 ? '' : 's'} de 90 × 60 cm, unos ${Math.round(acr?.cutM ?? 0)} m de corte: las cuatro paredes de la caja (con dientes, van a la vista), dos tapas de Ø170 y bridas de Ø130, Ø64 y Ø44. ${sheetFiles(acr, LASER_PREFIX['acrilico-3'])}.`,
    `3) Acrílico negro de 3 mm: ${blk?.pieces ?? 0} piezas chicas (una placa de 60 × 70 mm con ventana y dos tiras de 60 × 3 mm) en un retazo de 20 × 30 cm. Archivo ${LASER_PREFIX['acrilico-negro-3']}-hoja-1.`,
    '',
    'Detalles:',
    '- Archivos a escala real en milímetros: DXF R12 (abre en AutoCAD 2010/2013, CorelDRAW y LightBurn), y los mismos en SVG y PDF. Rojo = corte, azul = marcado vectorial ligero, negro = rótulo grabado (opcional).',
    `- Las piezas encajan con la mano por dientes y ranuras, sin tornillos: las ranuras ya vienen ${n1(st.fit.acrossMm)} mm más anchas que el espesor y ${n1(st.fit.alongMm)} mm más largas que su pestaña. Los archivos ya traen compensado un kerf de ${n2(SHEET_MATERIALS.mdf.kerfMm)} mm en MDF y ${n2(SHEET_MATERIALS['acrilico-3'].kerfMm)} mm en acrílico: si el de su máquina es distinto, avísenme y se los mando ajustados.`,
    `- Antes de cortar todo, por favor midan con vernier el espesor real del MDF y del acrílico, y corten primero las piezas de prueba E10 y E11 (MDF) y A10 y A11 (acrílico). La ranura del centro es la de los archivos (${n2(t + st.fit.acrossMm)} mm para el MDF y ${n2(st.asm.base.acrT + st.fit.acrossMm)} mm para el acrílico): la llave debe entrar con la mano, sin golpes y sin bailar. Si no, les mando los archivos con el espesor que midan; se regeneran en un minuto.`,
    '- El acrílico con su película protectora por las dos caras: las paredes van a la vista y no deben rayarse. No hace falta pulir cantos.',
    '- Por favor cotícenme por separado material y minutos de corte, y el tiempo de entrega.',
    '',
    'Gracias.',
  ];
  return lines.join('\n');
}

/** mensaje para cotizar la impresión 3D */
export function printRequestText(parts: PrintedPart[], pe: PrintQuantities): string {
  const lines = [
    `Hola, buen día. Quiero cotizar la impresión 3D en PETG de ${pe.pieces} piezas (${parts.length} distintas), para recoger en CDMX.`,
    '',
    `Son ${parts.length} archivos y cada uno ya trae todas las copias de su pieza acomodadas en la cama: se imprime cada archivo una sola vez, sin multiplicar. El nombre dice cuántas piezas trae:`,
    '',
    ...parts.map((p) => `- ${p.file}${p.qty > 1 ? ` (${p.qty} piezas en el archivo)` : ''}`),
    '',
    `En total deben salir ${pe.pieces} piezas; al entregarlas, por favor cuéntenlas con esta lista.`,
    '',
    'Detalles:',
    '- STL en milímetros, ya orientados para imprimir (z hacia arriba) y revisados: son sólidos cerrados y no necesitan soportes.',
    '- Material: PETG, no PLA: varias piezas llevan broches que se flexionan y otras van pegadas a ejes de acero. Color gris oscuro o negro; los núcleos y los rodillos pueden ir en blanco o natural.',
    '- Ajustes: boquilla de 0,4 mm, capa de 0,2 mm, 3 perímetros y 20 % de relleno (4 perímetros en los postes con broche).',
    '- Tolerancias que importan: los asientos de rodamiento miden Ø22,05 mm para un 608ZZ a presión y los barrenos de eje Ø7,9 (a presión) u Ø8,2 mm (holgado). Si su máquina saca los barrenos más chicos, díganme cuánto y los ajusto.',
    `- Peso estimado: unos ${Math.round(pe.grams)} g; unas ${Math.round(pe.hours)} h de máquina a velocidad normal.`,
    '- Por favor cotícenme el total y el tiempo de entrega; si cobran por minuto, el tiempo que les da su laminador.',
    '',
    'Gracias.',
  ];
  return lines.join('\n');
}

/** tabla de piezas de corte (Markdown) */
export function laserTableMd(st: ReelsStructure): string {
  const rows = st.parts.map((p) => {
    const xs = p.profile.outer.map((q) => q.x);
    const ys = p.profile.outer.map((q) => q.y);
    const w = Math.max(...xs) - Math.min(...xs);
    const h = Math.max(...ys) - Math.min(...ys);
    return `| ${p.id} | ${p.name} | ${p.qty} | ${sheetLabel(p.material, p.thicknessMm).short} | ${w.toFixed(0)} × ${h.toFixed(0)} | ${p.step || 'prueba'} | ${p.role}${p.glue ? ` · ${p.glue}` : ''} |`;
  });
  return ['| Código | Pieza | Cant. | Material | mm | Paso | Qué hace |', '|---|---|---|---|---|---|---|', ...rows].join('\n');
}

/** tabla de piezas impresas (Markdown) */
export function printTableMd(parts: PrintedPart[]): string {
  const rows = parts.map((p) => `| ${p.id} | \`${p.file}\` | ${p.name} | **${p.qty}** | ${p.step} | ${Math.round(printedGrams(p) / p.qty)} | ${p.bboxMm.map((x) => x.toFixed(0)).join(' × ')} | ${p.print} |`);
  return ['| Código | Archivo | Pieza | Piezas (el archivo las trae todas) | Paso | g c/u | Caja (mm) | Cómo imprimir |', '|---|---|---|---|---|---|---|---|', ...rows].join('\n');
}

/** «I01 ×2, A06 ×2, epoxy»: lo que entra en un paso, con cuántas van de cada pieza cortada o impresa */
export function stepPartsText(ids: string[], qty: (id: string) => number | undefined): string {
  return ids.map((id) => {
    const n = qty(id);
    return n && n > 1 ? `${id} ×${n}` : id;
  }).join(', ');
}

/** cuántas van de una pieza de corte (E/A/N) o impresa (I) */
export function pieceQty(st: ReelsStructure, parts: PrintedPart[]): (id: string) => number | undefined {
  return (id) => st.parts.find((q) => q.id === id)?.qty ?? parts.find((q) => q.id === id)?.qty;
}

/** README del paquete para los talleres (también va a docs/FABRICACION-TAMBORES.md) */
export function fabricationReadme(o: { st: ReelsStructure; laser: LaserQuantities[]; parts: PrintedPart[]; pe: PrintQuantities; files: { laser: string[]; stl: string[]; zip: string }; date: string; checks?: string[] }): string {
  const { st, laser, parts, pe } = o;
  const qty = pieceQty(st, parts);
  const steps = st.steps
    .map((s) => [`**${s.n}. ${s.title}**`, ...s.text.map((t) => `   - ${t}`), `   - Entran: ${stepPartsText(s.parts, qty)}`, ...s.supplies.map((u) => `   - ${u.what}: ${u.where}`), ...(s.bench ? [`   - Antes de seguir, ${s.bench.label.toLowerCase()}: https://ericmargay.github.io/praxiboscopic/${s.bench.page}. ${s.bench.why}`] : [])].join('\n'))
    .join('\n\n');
  return [
    '<!-- Generado por scripts/fabricar.mjs (ADR-0012); vuelve a generarlo tras cambiar la mesa: node scripts/fabricar.mjs [--mdf=5.5] -->',
    '',
    '# Mesa de dos tambores · paquete para los talleres',
    '',
    `${o.date} · piso y cubierta de MDF de ${n1(st.mdfMm)} mm, paredes de acrílico transparente de ${n1(st.asm.base.acrT)} mm · ${st.parts.reduce((s, p) => s + p.qty, 0)} piezas de corte láser y ${pe.pieces} impresas en 3D. Armado a mano, sin tornillos: las paredes quedan atrapadas en ranuras del piso y de la cubierta, la tapa trasera lleva dos cuñas, las tapas se abrochan y lo demás se pega donde se indica. El único tornillo es el prisionero del cople de cada motor.`,
    '',
    '## Qué hay aquí',
    '',
    `- \`laser/\`: ${o.files.laser.length} archivos. Cada hoja en DXF R12 y SVG, y un PDF a escala 1:1 por material. Las piezas van acomodadas en hojas de 90 × 60 cm (87 × 57 útiles), con el kerf ya compensado.`,
    `- \`impresion-3d/\`: ${o.files.stl.length} STL, uno por pieza, ya orientados para imprimir. Cada uno trae todas las copias que van (${pe.pieces} piezas en total): se imprime una vez cada archivo.`,
    `- \`${o.files.zip}\`: todo lo anterior y este README, para mandarlo de una vez.`,
    '',
    '## Texto para el taller de corte láser',
    '',
    '```text',
    laserRequestText(st, laser),
    '```',
    '',
    '## Texto para el servicio de impresión 3D',
    '',
    '```text',
    printRequestText(parts, pe),
    '```',
    '',
    '## Piezas de corte láser',
    '',
    'Cada pieza lleva su código grabado en la cara que no se ve con la mesa armada. Las de prueba (E10, E11, A10 y A11) se cortan primero.',
    '',
    laserTableMd(st),
    '',
    '## Piezas impresas',
    '',
    `PETG (${PETG_G_CM3} g/cm³), boquilla de 0,4 mm, capa de 0,2 mm, 3 perímetros y 20 % de relleno. Al recibirlas, cuenta las ${pe.pieces} con la columna «Piezas»: de varias van más de una (${parts.filter((q) => q.qty > 1).map((q) => `${q.id} ×${q.qty}`).join(', ')}).`,
    '',
    printTableMd(parts),
    ...(o.checks?.length ? ['', 'Revisión de los STL (OMEGA `checkPrint`):', '', ...o.checks.map((c) => `- ${c}`)] : []),
    '',
    '## Cómo se arma',
    '',
    'Los mismos pasos que muestra *Mechanical Simulation → Ensamble sin tornillos* (`?demo=tambores&ensamble=1`).',
    '',
    steps,
    '',
    '## Si el MDF o el acrílico no miden lo que dicen',
    '',
    'Mide el espesor con vernier en tres puntos de cada hoja y regenera todo con esos valores: `node scripts/fabricar.mjs --mdf=5.7 --acrilico=2.8`. Dientes, ranuras, alturas y la lista de compras se recalculan.',
    '',
  ].join('\n');
}

// --- versión de acrílico de 6 mm (ADR-0020) -------------------------------------------------------------------------
/**
 * carpeta y ZIP del paquete de la base de acrílico. El del espesor elegido (5 mm) va en `fabricacion/tambores-acrilico/`;
 * los de otros espesores, al lado y con el espesor en el nombre: en el sitio quedan todas las versiones
 */
export const FAB_DIR_ACRYLIC = 'fabricacion/tambores-acrilico';
export const ZIP_NAME_ACRYLIC = 'mesa-tambores-acrilico-taller.zip';
const isDefaultSheet = (t: number) => Math.abs(t - ACRYLIC_BASE_MM) < 1e-6;
const mmTag = (t: number) => `${Math.round(t * 10) / 10}mm`;
export const acrylicFabDir = (t: number) => (isDefaultSheet(t) ? FAB_DIR_ACRYLIC : `${FAB_DIR_ACRYLIC}-${mmTag(t)}`);
export const acrylicZipName = (t: number) => (isDefaultSheet(t) ? ZIP_NAME_ACRYLIC : `mesa-tambores-acrilico-${mmTag(t)}-taller.zip`);
/** piezas que solo se cortan si las de MDF se rompen al desarmar la mesa: marco y topes de la fuente, y cuñas */
export const ACRYLIC_OPTIONAL = ['E07', 'E08', 'E09'] as const;

/** mensaje para cotizar el corte de la base de acrílico */
/** prefijo de los archivos de la base de acrílico con su espesor: «mesa-tambores-acrilico-transparente-5mm» */
export const acrylicBasePrefix = (t: number) => `mesa-tambores-acrilico-transparente-${Math.round(t * 10) / 10}mm`;

export function acrylicBaseRequestText(st: ReelsStructure, main: LaserQuantities, optional?: LaserQuantities): string {
  const t = st.mdfMm;
  const f = st.fit;
  const prefix = acrylicBasePrefix(t);
  return [
    'Hola, buen día. Quiero cotizar un corte láser CO2 con material incluido, para recoger en CDMX.',
    '',
    `1) Acrílico transparente (cristal) de ${n1(t)} mm: ${main.pieces} piezas (piso, cubierta en dos capas, cuatro costados y cuatro placas de torre, y dos piezas de prueba) en ${main.sheets} hoja${main.sheets === 1 ? '' : 's'} de 90 × 60 cm, unos ${Math.round(main.cutM)} m de corte. ${sheetFiles(main, prefix)}.`,
    ...(optional ? [`2) Opcional, del mismo acrílico: ${optional.pieces} piezas chicas (marco y dos topes de la fuente, y cuatro cuñas), unos ${Math.round(optional.cutM)} m de corte. ${sheetFiles(optional, `${prefix}-opcionales`)}. Solo si se las confirmo.`] : []),
    '',
    'Detalles:',
    '- Archivos a escala real en milímetros: DXF R12 (abre en AutoCAD 2010/2013, CorelDRAW y LightBurn), y los mismos en SVG y PDF. Rojo = corte, azul = marcado vectorial ligero, negro = rótulo grabado (opcional).',
    `- Las piezas encajan con la mano, sin tornillos y sin golpes: las ranuras ya vienen ${n1(f.acrossMm)} mm más anchas que el espesor y ${n1(f.alongMm)} mm más largas que su pestaña. Los archivos ya traen compensado un kerf de ${n2(SHEET_MATERIALS['acrilico-base'].kerfMm)} mm: si el de su máquina es distinto, avísenme y se los mando ajustados.`,
    `- Antes de cortar todo, por favor midan con vernier el espesor real de la hoja y corten primero la pieza de prueba E10 y la llave E11. La E11 debe entrar de canto con la mano en la ranura del centro de la fila de abajo (${n2(t + f.acrossMm)} mm), sin golpes y sin bailar. Si la hoja no mide ${n1(t)} mm, o la llave aprieta, les mando los archivos con el espesor medido; se regeneran en un minuto.`,
    '- Con su película protectora por las dos caras: todo queda a la vista y no debe rayarse. No hace falta pulir cantos.',
    '- Por favor cotícenme por separado material y minutos de corte, y el tiempo de entrega.',
    '',
    'Gracias.',
  ].join('\n');
}

/** README del paquete de la base de acrílico (también va a docs/FABRICACION-TAMBORES-ACRILICO.md) */
export function acrylicBaseReadme(o: {
  st: ReelsStructure;
  mdf: ReelsStructure;
  main: LaserQuantities;
  optional?: LaserQuantities;
  shims: PrintedPart[];
  cuts: { name: string; mdfMm: number; mm: number; note: string }[];
  files: { laser: string[]; stl: string[]; zip: string };
  date: string;
  checks?: string[];
}): string {
  const { st, mdf } = o;
  const B = st.asm.base;
  const t = st.mdfMm;
  const f = st.fit;
  const fm = mdf.fit;
  const cutIds = new Set(st.parts.filter((p) => p.material === 'acrilico-base').map((p) => p.id));
  const qty = (id: string) => st.parts.find((q) => q.id === id)?.qty ?? o.shims.find((q) => q.id === id)?.qty;
  const steps = st.steps
    .map((s) => [`**${s.n}. ${s.title}**`, ...s.text.map((x) => `   - ${x}`), `   - Entran: ${stepPartsText(s.parts, qty)}`, ...s.supplies.map((u) => `   - ${u.what}: ${u.where}`)].join('\n'))
    .join('\n\n');
  const table = laserTableMd({ ...st, parts: st.parts.filter((p) => cutIds.has(p.id)) });
  const H = B.innerH + B.floorT + B.deckT;
  const H0 = mdf.asm.base.innerH + mdf.asm.base.floorT + mdf.asm.base.deckT;
  const thinner = B.deckT < mdf.asm.base.deckT - 0.05;
  const tabsOut = Math.round((st.asm.print.deckT - B.deckT) * 10) / 10;
  const frameT = Math.max(t, mdf.mdfMm);
  return [
    '<!-- Generado por scripts/fabricar.mjs --base=acrilico (ADR-0020); vuelve a generarlo tras cambiar la mesa: node scripts/fabricar.mjs --base=acrilico [--espesor=6] -->',
    '',
    '# Mesa de dos tambores · base de acrílico · paquete para el taller',
    '',
    `${o.date} · piso, cubierta en dos capas y torres de los motores de acrílico transparente de ${n1(t)} mm, en lugar del MDF. Las paredes, la tapa trasera, las tapas, las bridas, la ventana y las piezas impresas son las que ya están hechas: no se vuelven a cortar ni a imprimir. Solo se ${o.shims.length === 1 ? 'suma una pieza impresa' : `suman ${o.shims.length} piezas impresas`} (${o.shims.map((q) => q.id).join(', ')}). La mesa ${H < H0 ? 'baja' : 'sube'} ${n1(Math.abs(H - H0))} mm: mide ${n1(H)} mm de alto.${tabsOut >= 0.3 ? ` Las pestañas de arriba de las paredes y de la tapa trasera miden lo que la cubierta de MDF: se liman ${n1(tabsOut)} mm antes de armar (paso 4).` : ''}`,
    '',
    '## Qué hay aquí',
    '',
    `- \`laser/\`: ${o.files.laser.length} archivos. Cada hoja en DXF R12 y SVG, y un PDF a escala 1:1, con las piezas acomodadas en hojas de 90 × 60 cm (87 × 57 útiles) y el kerf ya compensado.${o.optional ? ' Las piezas opcionales van en su propio archivo (`-opcionales`).' : ''}`,
    `- \`impresion-3d/\`: ${o.files.stl.length} STL, ${thinner ? 'el separador de la copa' : 'las calzas'}. Cada uno trae todas las copias que van.`,
    `- \`${o.files.zip}\`: todo lo anterior y este README, para mandarlo de una vez.`,
    '',
    '## Texto para el taller de corte láser',
    '',
    '```text',
    acrylicBaseRequestText(st, o.main, o.optional),
    '```',
    '',
    '## Por qué las ranuras ya no van justas',
    '',
    'En la versión de MDF cada ranura medía exactamente el espesor nominal de lo que recibe y el largo exacto de su pestaña. Los archivos ya traían el kerf compensado, así que eso fue lo que salió. El MDF y el acrílico reales miden un poco más que su nominal, y paredes y torres entraron a martillazos; casi no se pudieron sacar. El acrílico, además, no se deja apretar: a presión se estrella.',
    '',
    '| Encaje | Versión de MDF | Esta versión |',
    '|---|---|---|',
    `| Ancho de las ranuras (pestañas de pared, torres, marco y topes) | el espesor justo | ${n1(f.acrossMm)} mm más (paredes de 3 mm: ${n2(B.acrT + f.acrossMm)} mm; torres de ${n1(t)}: ${n2(t + f.acrossMm)} mm${frameT > t ? `; marco y topes de la fuente: ${n2(frameT + f.acrossMm)} mm, para que entren también los de MDF` : ''}) |`,
    `| Largo de las ranuras | el de la pestaña | ${n1(f.alongMm)} mm más, medio en cada punta: ahí no importa el hueco |`,
    `| Dientes de la cubierta y del piso que pasan por la tapa trasera | justos | ${n1(f.alongMm / 2)} mm más angostos de cada lado |`,
    `| Barreno de los 608 | ${n2(fm.bearingMm)} mm, a presión | ${n2(f.bearingMm)} mm, deslizante, con una gota de epóxico en la orilla |`,
    `| Barreno de los ejes de las guías | ${n2(fm.shaftMm)} mm, a presión | ${n2(f.shaftMm)} mm, deslizante, con epóxico |`,
    `| Barrenos de las espigas impresas | justos | ${n1(f.pegMm)} mm más, con epóxico |`,
    `| Hueco del motor en el collar | ${n1(fm.motorMm)} mm | ${n1(f.motorMm)} mm |`,
    '',
    '## Piezas de corte láser',
    '',
    `Cada pieza lleva su código grabado en la cara que no se ve con la mesa armada. La E10 y la E11 se cortan primero.${o.optional ? ` Las opcionales (${ACRYLIC_OPTIONAL.join(', ')}) solo se cortan si las de MDF se rompen al desarmar la mesa: las ranuras sirven para las dos.` : ''}`,
    '',
    table,
    '',
    '## Piezas impresas nuevas',
    '',
    thinner
      ? `La cubierta de acrílico mide ${n1(B.deckT)} mm en lugar de ${n1(mdf.asm.base.deckT)}. El brazo tensor apoya en el 608 de la copa, que cuelga de la cara de abajo: sin más, quedaría ${n1(mdf.asm.base.deckT - B.deckT)} mm alto y su rodillo rozaría con la brida el borde de la película. Un separador impreso entre la copa y la contracubierta la baja a su lugar, y con ella el brazo, el AS5600 y su imán. Los tambores apoyan en el 608 de la capa de arriba y quedan ${n1(st.asm.reelLift)} mm más arriba que con el MDF: cabe en el milímetro de margen de sus bridas, y no hay calza que los baje.`
      : `La cubierta de acrílico mide ${n1(B.deckT)} mm en lugar de ${n1(mdf.asm.base.deckT)}. Los tambores apoyan en la pista interior del 608 de la capa de arriba y el brazo tensor en la del 608 de la copa, que cuelga de la cara de abajo. Para que queden a la altura de la película con las piezas impresas de siempre, cada uno lleva una rondana delgada:`,
    '',
    '| Código | Archivo | Pieza | Piezas | Paso | Cómo imprimir |',
    '|---|---|---|---|---|---|',
    ...o.shims.map((q) => `| ${q.id} | \`${q.file}\` | ${q.name} | **${q.qty}** | ${q.step} | ${q.print} |`),
    ...(o.checks?.length ? ['', ...o.checks.map((c) => `- ${c}`)] : []),
    '',
    '## La varilla',
    '',
    `Con la cubierta ${thinner ? 'más delgada' : 'más gruesa'} cambian algunos tramos. Si ya cortaste los de la versión de MDF, sirven así:`,
    '',
    '| Tramo | Versión de MDF | Esta versión | Si ya está cortado |',
    '|---|---|---|---|',
    ...o.cuts.map((c) => `| ${c.name} | ${n1(c.mdfMm)} mm | ${n1(c.mm)} mm | ${c.note} |`),
    '',
    '## Cómo se arma',
    '',
    `Los mismos pasos que muestra *Mechanical Simulation → Ensamble sin tornillos* con la base de acrílico (\`?demo=tambores&base=acrilico${isDefaultSheet(t) ? '' : `&espesor=${Math.round(t * 10) / 10}`}&ensamble=1\`). Lo que cambia frente al MDF: la torre se arma completa antes de bajarla, nada entra a golpes, los 608 llevan una gota de epóxico, la cubierta se pega con cemento para acrílico${thinner ? ', las pestañas de arriba de las paredes se liman y la copa del pivote lleva su separador' : ' y van las dos calzas'}.`,
    '',
    steps,
    '',
    `## Si el acrílico no mide ${n1(t)} mm`,
    '',
    `Mide la hoja con vernier en tres puntos y regenera todo con ese valor: \`node scripts/fabricar.mjs --base=acrilico --espesor=${t === 5 ? '5.2' : '5.8'}\`. Ranuras, dientes, alturas y calzas se recalculan. Más delgado que ${n1(st.asm.print.layerT - 0.5)} mm no sirve: los tambores quedarían altos y su brida de abajo rozaría la película.`,
    '',
  ].join('\n');
}
