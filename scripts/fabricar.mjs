#!/usr/bin/env node
// Paquete para los talleres de la mesa de dos tambores (ADR-0012): corte láser (DXF R12, SVG y PDF 1:1 por material,
// con las piezas anidadas en hojas de 87 × 57 cm, kerf compensado y rótulos), los STL de las piezas impresas (sólidos
// de manifold-3d revisados con checkPrint de OMEGA), el README con los textos para cotizar, los estimados y los pasos de
// armado, y un ZIP con todo. Escribe en public/fabricacion/tambores/ (lo sirve Vite y va al sitio) y copia el README a
// docs/FABRICACION-TAMBORES.md.
//
//   node scripts/fabricar.mjs [--mdf=5.5] [--acrilico=3] [--lente=72] [--faltan=una-de-cada | --faltan=I01:1,I08:3]
//   node scripts/fabricar.mjs --base=acrilico [--espesor=6] [--acrilico=3]
//
// --base=acrilico (ADR-0020): piso, cubierta y torres de acrílico transparente de --espesor mm, con las paredes, la tapa
// trasera y las impresas que ya se hicieron para el MDF. Escribe solo lo que hay que cortar (y las calzas impresas) en
// public/fabricacion/tambores-acrilico/ y docs/FABRICACION-TAMBORES-ACRILICO.md; el paquete del MDF no se toca.
//
// --mdf y --acrilico: espesores reales medidos con vernier (mm); --lente: diámetro medido del cuerpo fijo de la lente, donde
// apoya en la cuna I13 (mm; 72 supuestos para la Yongnuo YN50mm F1.8N).
// Cada STL trae ya todas las copias de su pieza acomodadas en la cama. --faltan arma además impresion-3d/reposicion/ y
// mesa-tambores-reposicion.zip con solo las copias que faltan («una-de-cada»: lo que falta si llegó una de cada pieza).
import { mkdir, rm, writeFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { createServer } from 'vite';
import Module from 'manifold-3d';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const opt = new Map(process.argv.slice(2).map((a) => a.replace(/^--/, '').split('=')).map(([k, v]) => [k, v ?? '1']));
const mdfMm = opt.has('mdf') ? Number(opt.get('mdf')) : undefined;
const acrylicMm = opt.has('acrilico') ? Number(opt.get('acrilico')) : undefined;
const lensDiameterMm = opt.has('lente') ? Number(opt.get('lente')) : undefined;
const acrylicBase = opt.get('base') === 'acrilico';
if (opt.has('base') && !acrylicBase && opt.get('base') !== 'mdf') throw new Error(`--base: «${opt.get('base')}» no es mdf ni acrilico`);
const sheetMm = opt.has('espesor') ? Number(opt.get('espesor')) : undefined;

const mf = await Module();
mf.setup();
const server = await createServer({ root, configLoader: 'runner', configFile: false, logLevel: 'error', appType: 'custom', server: { middlewareMode: true, hmr: false, watch: null }, optimizeDeps: { noDiscovery: true, include: [] }, resolve: { dedupe: ['three', 'zod'] } });
try {
  const load = (m) => server.ssrLoadModule(m);
  const { deriveProject } = await load('/src/core/project.ts');
  const { reelsDemoProject } = await load('/src/core/video.ts');
  const { buildReelsStructure, SHEET_MATERIALS } = await load('/src/mech/structure.ts');
  const { reelsPrintedParts, printPlate, stlName } = await load('/src/fabricate/printed.ts');
  const { laserQuantities, printQuantities } = await load('/src/fabricate/quantities.ts');
  const { FAB_DIR, FAB_DIR_ACRYLIC, LASER_PREFIX, ZIP_NAME, ACRYLIC_OPTIONAL, fabricationReadme, acrylicBaseReadme, acrylicBasePrefix, acrylicFabDir, acrylicZipName } = await load('/src/fabricate/shops.ts');
  const { shaftCuts, sheetLabel } = await load('/src/mech/structure.ts');
  const { laserSvg, laserDxf, checkPrint, stlBinary, pointInPolygon, bbox } = await load('@aminoacid/omega/fabricate');
  const { buildPdf } = await load('/src/export/pdf.ts');
  const { zipStore } = await load('/src/export/zip.ts');

  const p = reelsDemoProject();
  const d = deriveProject(p);
  const st = acrylicBase ? buildReelsStructure(p, d, { base: 'acrilico', mdfMm: sheetMm, acrylicMm }) : buildReelsStructure(p, d, { mdfMm, acrylicMm });
  if (st.problems.length) throw new Error(`la estructura tiene problemas:\n${st.problems.join('\n')}`);
  const { reelsAssemblyProblems } = await load('/src/mech/assembly.ts');
  const asmProblems = reelsAssemblyProblems(st.asm, d);
  if (asmProblems.length) throw new Error(`el ensamble tiene problemas:\n${asmProblems.join('\n')}`);
  // con la base de acrílico solo se imprimen las calzas: lo demás ya está impreso
  const allParts = reelsPrintedParts(p, d, { lensDiameterMm }, st.asm);
  const parts = acrylicBase ? allParts.filter((q) => ['I17', 'I18', 'I19'].includes(q.id)) : allParts;
  // con la base de acrílico solo se corta ese material, y lo opcional va en su propio archivo
  const optionalIds = new Set(ACRYLIC_OPTIONAL);
  const only = (pred) => ({ ...st, parts: st.parts.filter(pred) });
  const laser = acrylicBase
    ? [
        { ...laserQuantities(only((q) => q.material === 'acrilico-base' && !optionalIds.has(q.id)))[0], prefix: acrylicBasePrefix(st.mdfMm), label: sheetLabel('acrilico-base', st.mdfMm).label },
        { ...laserQuantities(only((q) => q.material === 'acrilico-base' && optionalIds.has(q.id)))[0], prefix: `${acrylicBasePrefix(st.mdfMm)}-opcionales`, label: sheetLabel('acrilico-base', st.mdfMm).label, optional: true },
      ]
    : laserQuantities(st).map((e) => ({ ...e, prefix: LASER_PREFIX[e.material] }));
  const pe = printQuantities(parts);
  // cada espesor de acrílico en su carpeta: el de 5 mm en tambores-acrilico/, los demás al lado (no se reemplazan)
  const fabDir = acrylicBase ? acrylicFabDir(st.mdfMm) : FAB_DIR;
  const zipAcr = acrylicZipName(st.mdfMm);
  const out = path.join(root, 'public', fabDir);
  await rm(out, { recursive: true, force: true });
  await mkdir(path.join(out, 'laser'), { recursive: true });
  await mkdir(path.join(out, 'impresion-3d'), { recursive: true });
  const files = new Map();
  const put = async (rel, data) => {
    await writeFile(path.join(out, rel), data);
    files.set(rel, typeof data === 'string' ? new TextEncoder().encode(data) : data);
  };

  // --- corte láser ----------------------------------------------------------------------------------------------------
  const byId = new Map(st.parts.map((q) => [q.id, q]));
  const laserFiles = [];
  for (const e of laser) {
    if (e.nest.unplaced.length) throw new Error(`no cupo en la hoja: ${e.nest.unplaced.map((u) => u.id).join(', ')}`);
    const pdfPages = [];
    for (const ns of e.nest.sheets) {
      const paths = [];
      const texts = [];
      for (const pl of ns.placements) {
        const part = byId.get(pl.id);
        paths.push({ id: `${pl.id}-${pl.instance}`, layer: 'cut', shape: pl.shape });
        // marcas: la misma rotación y el centro de la caja de la pieza colocada
        const rot = (q) => (pl.rotationDeg === 90 ? { x: -q.y, y: q.x } : q);
        const b0 = bbox(part.profile.outer.map(rot));
        const b1 = bbox(pl.shape.outer);
        const dx = (b1.minX + b1.maxX) / 2 - (b0.minX + b0.maxX) / 2;
        const dy = (b1.minY + b1.maxY) / 2 - (b0.minY + b0.maxY) / 2;
        for (const m of part.marks) paths.push({ layer: 'score', shape: m.map(rot).map((q) => ({ x: q.x + dx, y: q.y + dy })) });
        // rótulo: el primer punto cerca del centro donde una caja de texto queda toda sobre material
        const h = Math.max(2.5, Math.min(5, 0.18 * Math.min(pl.widthMm, pl.heightMm)));
        const w = 0.62 * h * pl.label.length;
        const inside = (q) => pointInPolygon(q, pl.shape.outer) && !(pl.shape.holes ?? []).some((hole) => pointInPolygon(q, hole));
        const fits = (c) => [-1, 0, 1].every((sx) => [-1, 1].every((sy) => inside({ x: c.x + (sx * w) / 2 + sx * 1.5, y: c.y + (sy * h) / 2 + sy * 1.5 })));
        const cx = (b1.minX + b1.maxX) / 2;
        const cy = (b1.minY + b1.maxY) / 2;
        let spot = null;
        for (let r = 0; r < Math.max(pl.widthMm, pl.heightMm) / 2 && !spot; r += 3)
          for (let k = 0; k < 16 && !spot; k++) {
            const c = { x: cx + r * Math.cos((k * Math.PI) / 8), y: cy + r * Math.sin((k * Math.PI) / 8) };
            if (fits(c)) spot = c;
          }
        if (spot) texts.push({ text: pl.label, x: spot.x, y: spot.y - h / 2, heightMm: h, anchor: 'middle', layer: 'engrave' });
      }
      const sheet = { name: `${e.label}${e.optional ? ' (opcionales)' : ''} · hoja ${ns.index} de ${e.nest.sheets.length}`, widthMm: ns.sheet.widthMm, heightMm: ns.sheet.heightMm, paths, texts, material: e.label, thicknessMm: e.material === 'mdf' || e.material === 'acrilico-base' ? st.mdfMm : e.material === 'acrilico-3' ? st.asm.base.acrT : 3 };
      const base = `laser/${e.prefix}-hoja-${ns.index}`;
      await put(`${base}.svg`, laserSvg(sheet, { convention: 'generic' }));
      await put(`${base}.dxf`, laserDxf(sheet));
      laserFiles.push(`${base}.svg`, `${base}.dxf`);
      // PDF 1:1: rojo corte, azul marcas, negro rótulos (Y del PDF hacia abajo)
      const H = ns.sheet.heightMm;
      const ops = [];
      const ring = (r, color) => r.forEach((a, i) => {
        const b = r[(i + 1) % r.length];
        ops.push({ op: 'line', x1: a.x, y1: H - a.y, x2: b.x, y2: H - b.y, stroke: color, lineMm: 0.05 });
      });
      for (const pa of paths) {
        const prof = Array.isArray(pa.shape) ? { outer: pa.shape, holes: [] } : pa.shape;
        for (const r of [prof.outer, ...(prof.holes ?? [])]) ring(r, pa.layer === 'cut' ? [1, 0, 0] : [0, 0, 1]);
      }
      for (const t of texts) ops.push({ op: 'text', xMm: t.x - (0.3 * t.heightMm * t.text.length), yMm: H - t.y, text: t.text, sizePt: (t.heightMm / 0.3528) * 1.35, color: [0, 0, 0] });
      ops.push({ op: 'text', xMm: 6, yMm: 8, text: `Praxiboscopic · mesa de dos tambores · ${sheet.name} · escala 1:1, mm`, sizePt: 9, color: [0.4, 0.4, 0.4] });
      pdfPages.push({ widthMm: ns.sheet.widthMm, heightMm: H, ops });
    }
    const pdfName = `laser/${e.prefix}.pdf`;
    await put(pdfName, buildPdf({ title: `Praxiboscopic · ${e.label}${e.optional ? ' (opcionales)' : ''}`, pages: pdfPages, images: [] }));
    laserFiles.push(pdfName);
  }

  // --- impresión 3D ----------------------------------------------------------------------------------------------------
  const meshOf = (m) => {
    const mesh = m.getMesh();
    const positions = new Float32Array(mesh.numVert * 3);
    for (let i = 0; i < mesh.numVert; i++) for (let k = 0; k < 3; k++) positions[i * 3 + k] = mesh.vertProperties[i * mesh.numProp + k];
    return { positions, indices: mesh.triVerts };
  };
  /** el STL con `qty` copias de la pieza, revisado */
  const plateStl = (part, qty) => {
    const m = printPlate(mf, part, qty);
    if (m.status() !== 'NoError') throw new Error(`${part.id}: sólido inválido (${m.status()})`);
    const tm = meshOf(m);
    m.delete();
    if (!checkPrint(tm, { printer: 'bambu-a1', filament: 'petg', infill: 0.2 }).stats.watertight) throw new Error(`${part.id}: la malla no es estanca`);
    return stlBinary(tm, { header: `Praxiboscopic ${part.id} ${part.name} x${qty}` });
  };
  const stlFiles = [];
  const checks = [];
  for (const part of parts) {
    const m = part.build(mf);
    if (m.status() !== 'NoError') throw new Error(`${part.id}: sólido inválido (${m.status()})`);
    const r = checkPrint(meshOf(m), { printer: 'bambu-a1', filament: 'petg', infill: 0.2 });
    m.delete();
    if (!r.stats.watertight) throw new Error(`${part.id}: la malla no es estanca`);
    const rel = `impresion-3d/${part.file}`;
    await put(rel, plateStl(part, part.qty));
    stlFiles.push(rel);
    // la pared mínima de los broches y el espesor de las calzas son a propósito
    const notes = r.warnings.filter((w) => !/pared mínima/.test(w) || !/broche|I08|I09|I10|I17|I18|I19/.test(part.id + part.role));
    checks.push(`${part.id} ${part.name}: estanca, ${Math.abs(r.stats.volumeCm3).toFixed(1)} cm³, ${r.grams.estimated} g y ${Math.round(r.timeMin.estimated)} min cada una en una Bambu A1${part.qty > 1 ? `; el archivo trae las ${part.qty}` : ''}${notes.length ? ` · ${notes.join(' · ')}` : ''}`);
  }

  // --- reposición: solo las copias que faltan ----------------------------------------------------------------------
  let reposicion = null;
  if (opt.has('faltan') && acrylicBase) throw new Error('--faltan es para el paquete del MDF');
  if (opt.has('faltan')) {
    const spec = opt.get('faltan');
    const want = spec === 'una-de-cada' ? parts.filter((q) => q.qty > 1).map((q) => [q.id, q.qty - 1]) : spec.split(',').map((s) => s.split(':')).map(([id, n]) => [id.trim().toUpperCase(), Number(n ?? 1)]);
    const files = [];
    const lines = [];
    await mkdir(path.join(out, 'impresion-3d', 'reposicion'), { recursive: true });
    for (const [id, n] of want) {
      const part = parts.find((q) => q.id === id);
      if (!part || !(n >= 1)) throw new Error(`--faltan: no entiendo «${id}:${n}»`);
      const name = stlName(part, n);
      const data = plateStl(part, n);
      await writeFile(path.join(out, 'impresion-3d', 'reposicion', name), data);
      files.push({ name: `impresion-3d/reposicion/${name}`, data });
      lines.push(`- ${name}: ${n} × ${part.id} ${part.name} (van ${part.qty} en total)`);
    }
    const pieces = want.reduce((s, [, n]) => s + n, 0);
    const leeme = [
      `Reposición de piezas impresas · mesa de dos tambores · ${new Date().toLocaleDateString('es-MX')}`,
      '',
      `Faltan ${pieces} piezas en ${want.length} archivos. Cada archivo ya trae todas las copias que faltan de su pieza: se imprime una sola vez, sin multiplicar.`,
      '',
      ...lines,
      '',
      'Mismos ajustes que la primera vez: PETG, boquilla de 0,4 mm, capa de 0,2 mm, 3 perímetros y 20 % de relleno, sin soportes.',
      '',
    ].join('\n');
    files.push({ name: 'impresion-3d/reposicion/LEEME.txt', data: new TextEncoder().encode(leeme) });
    await writeFile(path.join(out, 'impresion-3d', 'reposicion', 'LEEME.txt'), leeme);
    const zipR = zipStore(files.map((f) => ({ name: `mesa-tambores-reposicion/${f.name.replace('impresion-3d/reposicion/', '')}`, data: f.data })));
    await writeFile(path.join(out, 'mesa-tambores-reposicion.zip'), zipR);
    reposicion = { zip: 'mesa-tambores-reposicion.zip', pieces, files: files.map((f) => f.name) };
  }

  // --- README, docs y ZIP -------------------------------------------------------------------------------------------
  const date = new Date().toLocaleDateString('es-MX');
  if (acrylicBase) {
    // la varilla: lo que cambia con la cubierta más gruesa y si sirven los tramos ya cortados para el MDF
    const mdf = buildReelsStructure(p, d, { acrylicMm });
    const before = new Map(shaftCuts(mdf.asm).map((c) => [c.id, c.mm]));
    const n1 = (x) => String(Math.round(x * 10) / 10).replace('.', ',');
    const same = (dmm) => Math.abs(dmm) < 0.05;
    const why = {
      reel: (dmm) => (same(dmm) ? 'Sirve igual' : 1 + dmm <= 0.2 ? 'No sirve: tocaría el eje del motor dentro del cople; se corta de nuevo' : dmm > 0 ? `Sirve: queda ${n1(1 + dmm)} mm arriba del eje del motor dentro del cople, en lugar de 1` : `Sirve. Si aún no está pegado, lo que sobra (${n1(-dmm)} mm) va arriba de la brida; si ya lo está, queda ${n1(1 + dmm)} mm arriba del eje del motor dentro del cople, en lugar de 1`),
      guide: (dmm) => (same(dmm) ? 'Sirve igual' : dmm > 0 ? `Sirve: su punta de abajo queda ${n1(dmm)} mm adentro de la cubierta; entra ${n1(st.asm.base.deckT - dmm)} mm con epóxico` : `Sirve: lo que sobra (${n1(-dmm)} mm) queda abajo, dentro de la caja`),
      dancer: (dmm) => (same(dmm) ? 'Sirve igual' : `Hay que cortarlo de ${n1(before.get('dancer') + dmm)} mm: no admite sobrante`),
      pivot: (dmm) => (same(dmm) ? 'Sirve igual' : dmm > 0 ? `Sirve: arriba queda ${n1(dmm)} mm abajo de la cara del brazo, y el cubo lo abraza ${n1(st.asm.pivotStack.armY[1] - st.asm.pivotStack.armY[0] - dmm)} mm con epóxico` : `Sirve: lo que sobra (${n1(-dmm)} mm) asoma arriba del brazo`),
    };
    const cuts = shaftCuts(st.asm).map((c) => ({ name: `${c.qty} × ${c.name}`, mdfMm: before.get(c.id), mm: c.mm, note: why[c.id](c.mm - before.get(c.id)) }));
    const [main, optional] = laser;
    const readme = acrylicBaseReadme({ st, mdf, main, optional, shims: parts, cuts, files: { laser: laserFiles, stl: stlFiles, zip: zipAcr }, date, checks });
    await put('README.md', readme);
    const docName = fabDir === FAB_DIR_ACRYLIC ? 'FABRICACION-TAMBORES-ACRILICO.md' : `FABRICACION-TAMBORES-ACRILICO-${Math.round(st.mdfMm * 10) / 10}MM.md`;
    await writeFile(path.join(root, 'docs', docName), readme);
    const zip = zipStore([...files].map(([name, data]) => ({ name: `${zipAcr.replace(/-taller\.zip$/, '')}/${name}`, data })));
    await writeFile(path.join(out, zipAcr), zip);
    await writeFile(path.join(out, 'manifest.json'), JSON.stringify({ date, base: 'acrilico', sheetMm: st.mdfMm, laser: laserFiles, stl: stlFiles, zip: zipAcr, zipBytes: zip.length }, null, 2));
    console.log(`→ public/${fabDir}: ${laserFiles.length} archivos de corte, ${stlFiles.length} STL, ${zipAcr} (${(zip.length / 1e6).toFixed(2)} MB) · docs/${docName}`);
    for (const e of laser) console.log(`  ${e.label}${e.optional ? ' (opcionales)' : ''}: ${e.pieces} piezas, ${e.cutM.toFixed(1)} m, ${e.sheets} hoja(s)`);
    console.log(`  impresas nuevas: ${parts.map((q) => `${q.id} ×${q.qty} de ${q.bboxMm[2]} mm`).join(', ')}`);
    console.log(`  varilla: ${cuts.map((c) => `${c.name} ${c.mdfMm} → ${c.mm}`).join(' · ')}`);
    process.exitCode = 0;
  } else {
  const readme = fabricationReadme({ st, laser, parts, pe, files: { laser: laserFiles, stl: stlFiles, zip: ZIP_NAME }, date, checks });
  await put('README.md', readme);
  await writeFile(path.join(root, 'docs', 'FABRICACION-TAMBORES.md'), readme);
  const zip = zipStore([...files].map(([name, data]) => ({ name: `mesa-tambores/${name}`, data })));
  await writeFile(path.join(out, ZIP_NAME), zip);
  // manifiesto para la página de compras
  await writeFile(path.join(out, 'manifest.json'), JSON.stringify({ date, mdfMm: st.mdfMm, laser: laserFiles, stl: stlFiles, zip: ZIP_NAME, zipBytes: zip.length, ...(reposicion ? { reposicion } : {}) }, null, 2));
  console.log(`→ public/${FAB_DIR}: ${laserFiles.length} archivos de corte, ${stlFiles.length} STL, ${ZIP_NAME} (${(zip.length / 1e6).toFixed(1)} MB) · docs/FABRICACION-TAMBORES.md`);
  for (const e of laser) console.log(`  ${e.label}: ${e.pieces} piezas, ${e.cutM.toFixed(1)} m, ${e.sheets} hoja(s)`);
  console.log(`  impresión: ${pe.pieces} piezas en ${stlFiles.length} archivos (cada uno con todas sus copias), ${Math.round(pe.grams)} g, ${pe.hours.toFixed(1)} h`);
  if (reposicion) console.log(`  reposición: ${reposicion.pieces} piezas en ${reposicion.files.length - 1} archivos → ${reposicion.zip}`);
  console.log('  (los costos estimados están en private/costos: node private/costos/reporte.mjs)');
  }
} finally {
  await server.close();
}
