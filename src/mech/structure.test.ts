import { describe, expect, it } from 'vitest';
import { pointInPolygon } from '@aminoacid/omega/fabricate';
import { deriveProject } from '../core/project';
import { reelsDemoProject } from '../core/video';
import { buildReelsStructure, REELS_FEET, shaftCuts, shaftCutsText, type LaserPart, type V3 } from './structure';
import { PSU_MM, reelsAssemblyProblems } from './assembly';
import { laserQuantities, printQuantities } from '../fabricate/quantities';
import { reelsPrintedParts } from '../fabricate/printed';
import { laserRequestText, printRequestText } from '../fabricate/shops';

const p = reelsDemoProject();
const d = deriveProject(p);
const st = buildReelsStructure(p, d);
const byId = (id: string) => st.parts.find((x) => x.id === id)!;

/** ¿el punto de la mesa cae dentro del material de la pieza (en alguno de sus marcos)? */
function inside(part: LaserPart, q: V3): boolean {
  return part.frames.some((f) => {
    const dd: V3 = [q[0] - f.o[0], q[1] - f.o[1], q[2] - f.o[2]];
    const dot = (a: V3) => a[0] * dd[0] + a[1] * dd[1] + a[2] * dd[2];
    const w = dot(f.n);
    if (w < 0 || w > part.thicknessMm) return false;
    const pt = { x: dot(f.u), y: dot(f.v) };
    return pointInPolygon(pt, part.profile.outer) && !(part.profile.holes ?? []).some((h) => pointInPolygon(pt, h));
  });
}

describe('mesa de dos tambores: estructura de corte láser sin tornillos (ADR-0012)', () => {
  it('todos los contornos salen de una pieza y con sus huecos dentro', () => {
    expect(st.problems).toEqual([]);
    for (const part of st.parts) for (const h of part.profile.holes ?? []) for (const q of h) expect(pointInPolygon(q, part.profile.outer), `${part.id}`).toBe(true);
  });

  it('las marcas de grabado caen sobre material: dentro de la pieza y sin tocar ningún hueco', () => {
    const near = (a: { x: number; y: number }, poly: { x: number; y: number }[]) => poly.some((b, i) => {
      const c = poly[(i + 1) % poly.length];
      const L2 = (c.x - b.x) ** 2 + (c.y - b.y) ** 2 || 1;
      const s = Math.max(0, Math.min(1, ((a.x - b.x) * (c.x - b.x) + (a.y - b.y) * (c.y - b.y)) / L2));
      return Math.hypot(a.x - b.x - s * (c.x - b.x), a.y - b.y - s * (c.y - b.y)) < 1;
    });
    for (const part of st.parts) for (const m of part.marks) for (const q of m) {
      expect(pointInPolygon(q, part.profile.outer), `${part.id}: marca fuera de la pieza`).toBe(true);
      for (const h of part.profile.holes ?? []) expect(pointInPolygon(q, h) || near(q, h), `${part.id}: marca sobre un hueco o a menos de 1 mm`).toBe(false);
    }
    // la E10 numera sus cinco ranuras de cada fila con 1 a 5 rayitas
    expect(byId('E10').marks.length).toBe(2 * (1 + 2 + 3 + 4 + 5));
    // el piso no lleva marcas: su cara marcada queda dentro de la caja y se vería a través del acrílico
    expect(byId('E01').marks).toEqual([]);
  });

  it('las cuatro patas van bajo el piso, en material: lejos de las orillas y de las ranuras de los cinchos', () => {
    const floor = byId('E01');
    const f = floor.frames[0];
    const B = st.asm.base;
    expect(st.feet).toHaveLength(4);
    for (const q of st.feet) {
      // centro de la pata en el plano del piso y su contorno cada 15°
      const c = { x: q.x - f.o[0], z: q.z - f.o[2] };
      const local = (x: number, z: number) => ({ x: x * f.u[0] + z * f.u[2], y: x * f.v[0] + z * f.v[2] });
      const R = REELS_FEET.diameterMm / 2 + 2;
      for (let k = 0; k < 24; k++) {
        const a = (k * Math.PI) / 12;
        const pt = local(c.x + R * Math.cos(a), c.z + R * Math.sin(a));
        expect(pointInPolygon(pt, floor.profile.outer), 'pata fuera del piso').toBe(true);
        for (const h of floor.profile.holes ?? []) expect(pointInPolygon(pt, h), 'pata sobre una ranura').toBe(false);
      }
      expect(Math.min(q.x - B.x0, B.x1 - q.x, q.z - B.z0, B.z1 - q.z)).toBeCloseTo(REELS_FEET.insetMm, 6);
    }
  });

  it('la fuente LRS-150F-24 cabe de pie en el hueco ya cortado: entre los topes E08, entre la tapa trasera y el marco E07 y bajo la cubierta', () => {
    const a = st.asm;
    const B = a.base;
    // el hueco se cortó para la UE-120-24 de 199 × 42 mm: los topes y el marco no se mueven
    for (const s of a.psuStops) expect(Math.abs(s.x) - st.mdfMm / 2).toBeCloseTo(99.5, 6);
    expect(a.psuFrame.z0 - B.inner.z0).toBeCloseTo(43, 6);
    for (const s of a.psuStops) expect(Math.abs(s.x) - st.mdfMm / 2).toBeGreaterThan(PSU_MM.l / 2);
    expect(a.psu.z - PSU_MM.h / 2).toBeGreaterThanOrEqual(B.inner.z0);
    expect(a.psu.z + PSU_MM.h / 2).toBeLessThanOrEqual(a.psuFrame.z0);
    expect(B.floorTop + PSU_MM.w).toBeLessThan(-B.deckT);
  });

  it.each([
    ['MDF', st],
    ['acrílico de 5 mm', buildReelsStructure(p, d, { base: 'acrilico' })],
    ['acrílico de 6 mm', buildReelsStructure(p, d, { base: 'acrilico', mdfMm: 6 })],
  ] as const)('en cada arista de la caja los dientes de una pieza llenan las muescas de la otra: nunca se enciman y solo quedan las holguras (%s)', (_, s) => {
    const sid = (id: string) => s.parts.find((x) => x.id === id)!;
    const faces = ['E01', 'E02', 'E03', 'A01', 'A02', 'A03', 'A04'].map(sid);
    const B = s.asm.base;
    const tA = B.acrT;
    const wx = [B.x0 + B.inset, B.x1 - B.inset];
    const wzF = B.z1 - B.inset;
    const xs = [wx[0] + tA / 2, wx[1] - tA / 2];
    const ys = [B.bottom + B.mdfT / 2, -B.layerT / 2, -1.5 * B.layerT];
    const zs = [B.z0 + tA / 2, wzF - tA / 2];
    // recorre cada arista a lo largo, en su centro, cada 1,37 mm (un paso que no cae en la frontera entre dientes)
    const samples: V3[] = [];
    for (let x = wx[0] + 0.43; x < wx[1]; x += 1.37) for (const y of ys) for (const z of zs) samples.push([x, y, z]);
    for (let z = B.z0 + 0.43; z < wzF; z += 1.37) for (const y of ys) for (const x of xs) samples.push([x, y, z]);
    for (let y = B.bottom + 0.43; y < 0; y += 1.37) for (const x of xs) for (const z of zs) samples.push([x, y, z]);
    // la ventana de cada cuña entra 0,5 mm en la tapa trasera a propósito
    const wedge = (q: V3) => q[2] < B.z0 + tA && q[1] > -2 * B.layerT && sid('E09').frames.some((f) => Math.abs(q[0] - (f.o[0] + B.mdfT / 2)) < 4);
    let one = 0;
    let gaps = 0;
    for (const q of samples) {
      if (wedge(q)) continue;
      const n = faces.filter((f) => inside(f, q)).length;
      expect(n, `(${q.map((v) => v.toFixed(1)).join(', ')})`).toBeLessThanOrEqual(1);
      if (n === 1) one++;
      else gaps++;
    }
    expect(one).toBeGreaterThan(1500);
    // los huecos son la holgura de 0,1 mm entre dientes de acrílico y el milímetro de más a lo largo de cada ranura de
    // pared en piso y cubierta (ADR-0020): pocos puntos caen en ellos
    expect(gaps).toBeGreaterThan(0);
    expect(gaps / (one + gaps)).toBeLessThan(0.03);
  });

  it('las paredes de acrílico quedan atrapadas: sus pestañas entran en ranuras cerradas del piso y de la cubierta', () => {
    const B = st.asm.base;
    expect(byId('A01').material).toBe('acrilico-3');
    expect(byId('A04').material).toBe('acrilico-3');
    expect(byId('E01').material).toBe('mdf');
    // a 2 mm de la orilla, sobre la pared de enfrente, el piso es MDF continuo (la ranura no llega a la orilla)
    for (let x = B.x0 + 20; x < B.x1 - 20; x += 3) expect(inside(byId('E01'), [x, B.bottom + B.mdfT / 2, B.z1 - 2])).toBe(true);
  });

  it('con el MDF y el acrílico que se midan (5,7 y 2,8 mm) se redibujan ranuras, dientes y alturas', () => {
    const s2 = buildReelsStructure(p, d, { mdfMm: 5.7, acrylicMm: 2.8 });
    expect(s2.problems).toEqual([]);
    expect(s2.mdfMm).toBe(5.7);
    expect(s2.asm.base.deckT).toBeCloseTo(11.4, 6);
    const shortSides = (s: typeof st) => {
      const floor = s.parts.find((x) => x.id === 'E01')!;
      return floor.profile.holes!.filter((h) => h.length === 4).map((h) => {
        const xs = h.map((q) => q.x);
        const ys = h.map((q) => q.y);
        return Math.round(Math.min(Math.max(...xs) - Math.min(...xs), Math.max(...ys) - Math.min(...ys)) * 100) / 100;
      });
    };
    // ranuras de las torres (MDF) y de las paredes (acrílico): 0,2 mm más anchas que el espesor (ADR-0020)
    expect(shortSides(st)).toContain(5.7);
    expect(shortSides(st)).toContain(3.2);
    expect(shortSides(s2)).toContain(5.9);
    expect(shortSides(s2)).toContain(3);
    // y ninguna del ancho justo del material, como las que entraron a martillazos
    expect(shortSides(st)).not.toContain(5.5);
    expect(shortSides(st)).not.toContain(3);
  });

  it('las ranuras de las pestañas son más largas que la pestaña: 1 mm, medio en cada punta (ADR-0020)', () => {
    const floor = byId('E01');
    const sizes = floor.profile.holes!.filter((h) => h.length === 4).map((h) => {
      const xs = h.map((q) => q.x);
      const ys = h.map((q) => q.y);
      const w = Math.max(...xs) - Math.min(...xs);
      const l = Math.max(...ys) - Math.min(...ys);
      return [Math.round(Math.min(w, l) * 100) / 100, Math.round(Math.max(w, l) * 100) / 100];
    });
    // torres: pestaña de 8 mm → ranura de 9; marco y topes de la fuente: 12 → 13
    expect(sizes).toContainEqual([5.7, 9]);
    expect(sizes).toContainEqual([5.7, 13]);
    // las paredes: cada ranura de 3,2 mide lo que la pestaña de abajo de su pared más 1 mm
    const tabLengths = ['A01', 'A02', 'A03'].flatMap((id) => {
      const o = byId(id).profile.outer;
      const minV = Math.min(...o.map((q) => q.y));
      return o.flatMap((q, i) => {
        const r = o[(i + 1) % o.length];
        return Math.abs(q.y - minV) < 1e-6 && Math.abs(r.y - minV) < 1e-6 ? [Math.abs(r.x - q.x)] : [];
      });
    });
    const wallSlots = sizes.filter(([w]) => w === 3.2);
    expect(wallSlots.length).toBeGreaterThan(10);
    for (const [, l] of wallSlots) expect(tabLengths.some((tl) => Math.abs(l - (tl + 1)) < 0.02), `ranura de ${l}`).toBe(true);
  });

  it('cada pieza que va en la mesa entra en uno de los 12 pasos del ensamble', () => {
    expect(st.steps).toHaveLength(12);
    const named = new Set(st.steps.flatMap((s) => s.parts));
    for (const part of st.parts.filter((x) => x.frames.length)) {
      expect(part.step, part.id).toBeGreaterThanOrEqual(1);
      expect(part.step, part.id).toBeLessThanOrEqual(12);
      expect(named.has(part.id), part.id).toBe(true);
    }
  });

  it('el motor se para antes que su torre: el collar queda arriba del conector y no lo deja pasar', () => {
    const tw = st.asm.towers[0];
    const B = st.asm.base;
    // el conector JST del 17HS8401 va de 4 a 10 mm sobre la base del motor y sobresale 6 mm del cuerpo de 42,3
    expect(tw.collarY[0] - B.floorTop).toBeGreaterThan(12);
    expect(42.3 / 2 + 6).toBeGreaterThan(42.6 / 2);
    for (const id of ['E04', 'E05']) expect(byId(id).step, id).toBe(2);
    const [s1, s2] = st.steps;
    expect(s1.parts).not.toContain('E04');
    const motorLine = s2.text.findIndex((x) => x.includes('Parar cada motor'));
    const towerLine = s2.text.findIndex((x) => x.includes('bajarla sobre su motor'));
    expect(motorLine).toBeGreaterThanOrEqual(0);
    expect(towerLine).toBeGreaterThan(motorLine);
    // el cople queda 10 mm arriba de la cara del motor
    expect(s2.text[0]).toContain('10 mm arriba de su cara');
  });

  it('la varilla de 600 mm da los seis ejes con las medidas del ensamble', () => {
    const cuts = shaftCuts(st.asm);
    expect(cuts.map((c) => [c.id, c.qty, c.mm])).toEqual([
      ['reel', 2, 98.5],
      ['guide', 2, 67.5],
      ['dancer', 1, 60.5],
      ['pivot', 1, 40],
    ]);
    for (const c of cuts) expect(Math.abs(c.y1 - c.y0 - c.mm), c.id).toBeLessThanOrEqual(0.25);
    // con 1,5 mm de segueta por corte y 1 mm de sobra para limar, alcanza y queda repuesto para un eje de tambor
    const used = cuts.reduce((acc, c) => acc + c.qty * (c.mm + 1 + 1.5), 0);
    expect(600 - used).toBeGreaterThan(cuts[0].mm + 2.5);
    expect(shaftCutsText(cuts)).toBe('2 de 98,5 mm (tambores), 2 de 67,5 (guías), 1 de 60,5 (rodillo tensor) y 1 de 40 (pivote)');
    // el eje del tambor baja hasta 1 mm sobre el del motor, dentro del cople
    expect(cuts[0].y0 - (st.asm.motor.faceY + 24)).toBeCloseTo(1, 6);
    expect(st.steps[0].text.join(' ')).toContain('98,5');
    expect(st.steps[5].text[0]).toContain('eje de 98,5 mm');
    // con otro MDF cambia el eje de las guías, que atraviesa la cubierta doble
    const s2 = buildReelsStructure(p, d, { mdfMm: 5.7, acrylicMm: 2.8 });
    const raw = (cs: ReturnType<typeof shaftCuts>) => cs.find((c) => c.id === 'guide')!;
    const g2 = raw(shaftCuts(s2.asm));
    expect(g2.y1 - g2.y0).toBeGreaterThan(raw(cuts).y1 - raw(cuts).y0);
  });

  it('las cuñas sujetan la tapa trasera: dos dientes de la cubierta la atraviesan con su ventana', () => {
    const wedges = byId('E09');
    expect(wedges.frames).toHaveLength(2);
    expect(wedges.qty).toBe(4);
    // la ventana está en las dos capas de la cubierta
    for (const id of ['E02', 'E03']) {
      const deck = byId(id);
      for (const f of wedges.frames) expect(inside(deck, [f.o[0] + st.mdfMm / 2, -st.asm.base.layerT / 2, st.asm.base.z0 - 3])).toBe(false);
    }
  });

  it('todo cabe en hojas de 87 × 57 cm: una de MDF y una de acrílico; la impresión pesa unos 370 g', () => {
    const laser = laserQuantities(st);
    for (const e of laser) expect(e.nest.unplaced, e.material).toEqual([]);
    const mdf = laser.find((e) => e.material === 'mdf')!;
    expect(mdf.sheets).toBe(1);
    expect(mdf.cutM).toBeGreaterThan(12);
    expect(laser.find((e) => e.material === 'acrilico-3')!.sheets).toBe(1);
    const pq = printQuantities(reelsPrintedParts(p, d));
    expect(pq.pieces).toBe(28);
    expect(pq.grams).toBeGreaterThan(250);
    expect(pq.grams).toBeLessThan(550);
  });

  it('los textos para los talleres dicen material, archivos, kerf y piezas de prueba', () => {
    const laser = laserQuantities(st);
    const t = laserRequestText(st, laser);
    expect(t).toContain('MDF de 5,5 mm');
    expect(t).toContain('E10');
    expect(t).toContain('cuatro paredes');
    expect(t).toContain('DXF R12');
    const parts = reelsPrintedParts(p, d);
    const u = printRequestText(parts, printQuantities(parts));
    expect(u).toContain('PETG');
    // cada archivo trae todas sus copias y lo dice en el nombre: en la primera impresión llegó una de cada
    expect(u).toContain('I01-nucleo-tambor-2-piezas.stl (2 piezas en el archivo)');
    expect(u).toContain('se imprime cada archivo una sola vez');
    expect(u).toContain('Ø22,05');
    // lo que se manda a los talleres no lleva precios ni tarifas
    for (const txt of [t, u]) expect(txt).not.toMatch(/\$|MXN|FIC/);
  });

  describe('la versión de acrílico (ADR-0020)', () => {
    const sa = buildReelsStructure(p, d, { base: 'acrilico' });
    const s6 = buildReelsStructure(p, d, { base: 'acrilico', mdfMm: 6 });
    const aa = sa.asm;
    const a6 = s6.asm;
    const am = st.asm;
    const byIdA = (id: string) => sa.parts.find((x) => x.id === id)!;
    const dims = (s: typeof st, id: string) =>
      s.parts
        .find((x) => x.id === id)!
        .profile.holes!.map((h) => {
          const xs = h.map((q) => q.x);
          const ys = h.map((q) => q.y);
          return [Math.round((Math.max(...xs) - Math.min(...xs)) * 100) / 100, Math.round((Math.max(...ys) - Math.min(...ys)) * 100) / 100].sort((x, y) => x - y);
        });

    it('por omisión, piso, cubierta y torres son de acrílico de 5 mm (lo que eligió Eric) y no hay problemas', () => {
      for (const s of [sa, s6]) {
        expect(s.problems).toEqual([]);
        expect(reelsAssemblyProblems(s.asm, d)).toEqual([]);
        expect(s.base).toBe('acrilico');
      }
      for (const id of ['E01', 'E02', 'E03', 'E04', 'E05', 'E06', 'E07', 'E08', 'E09', 'E10', 'E11']) {
        expect(byIdA(id).material, id).toBe('acrilico-base');
        expect(byIdA(id).thicknessMm, id).toBe(5);
      }
      for (const id of ['A01', 'A02', 'A03', 'A04', 'A05', 'N01']) expect(byIdA(id).material, id).toBe(byId(id).material);
      // más delgado que 5 mm los tambores quedarían demasiado altos
      expect(reelsAssemblyProblems(buildReelsStructure(p, d, { base: 'acrilico', mdfMm: 4.5 }).asm, d).join(' ')).toMatch(/demasiado delgada/);
    });

    it('las paredes y la tapa trasera ya cortadas para el MDF sirven: mismo alto de adentro y pestañas en el mismo lugar', () => {
      for (const s of [sa, s6]) {
        expect(s.asm.base.innerH).toBeCloseTo(am.base.innerH, 6);
        expect(s.asm.base.x1 - s.asm.base.x0).toBeCloseTo(am.base.x1 - am.base.x0, 6);
        expect(s.asm.base.z1 - s.asm.base.z0).toBeCloseTo(am.base.z1 - am.base.z0, 6);
        for (const id of ['A01', 'A02', 'A03', 'A04']) {
          const us = (part: { profile: { outer: { x: number }[] } }) => [...new Set(part.profile.outer.map((q) => q.x.toFixed(3)))].sort();
          expect(us(s.parts.find((x) => x.id === id)!), id).toEqual(us(byId(id)));
        }
      }
      expect(am.base.innerH).toBeCloseTo(108.5, 6);
      // tres capas de 5 en lugar de 5,5: la mesa baja 1,5 mm; con 6, sube 1,5
      expect(aa.base.innerH + aa.base.floorT + aa.base.deckT).toBeCloseTo(123.5, 6);
      expect(a6.base.innerH + a6.base.floorT + a6.base.deckT).toBeCloseTo(126.5, 6);
    });

    it('con 5 mm, un separador baja la copa y el brazo queda donde estaba; los tambores suben medio milímetro', () => {
      expect(aa.shims).toEqual({ reel: 0, arm: 0, cup: 1 });
      expect(aa.reelLift).toBeCloseTo(0.5, 6);
      // toda la pila del pivote, como con el MDF: brazo, casquillo, copa, imán y AS5600
      expect(aa.pivotStack.armY[0]).toBeCloseTo(am.pivotStack.armY[0], 6);
      expect(aa.pivotStack.armY[1]).toBeCloseTo(am.pivotStack.armY[1], 6);
      expect(aa.pivotStack.bossTopY).toBeCloseTo(am.pivotStack.bossTopY, 6);
      expect(aa.pivotStack.cupY).toEqual(am.pivotStack.cupY);
      expect(aa.as5600.y).toBeCloseTo(am.as5600.y, 6);
      // el separador llena lo que le falta a la cubierta
      expect(-aa.pivotStack.cupY[1] - aa.base.deckT).toBeCloseTo(1, 6);
      // los tambores: medio milímetro más arriba, dentro del milímetro de margen de sus bridas
      expect(aa.deckBearingTopY - am.deckBearingTopY).toBeCloseTo(0.5, 6);
      expect(aa.filmBottom - aa.flangeLowY - aa.reelLift).toBeGreaterThanOrEqual(0.5);
      // las impresas son las mismas: solo se suma el separador
      const pm = reelsPrintedParts(p, d, {}, am);
      const pa = reelsPrintedParts(p, d, {}, aa);
      expect(pa.map((q) => q.id)).toEqual([...pm.map((q) => q.id), 'I19']);
      for (const q of pm) {
        const r = pa.find((x) => x.id === q.id)!;
        expect(r.bboxMm, q.id).toEqual(q.bboxMm);
        expect(r.solidCm3, q.id).toBeCloseTo(q.solidCm3, 6);
      }
      // la varilla de los tambores y la de las guías se acortan; rodillo y pivote no cambian
      const cut = (s: typeof st) => Object.fromEntries(shaftCuts(s.asm).map((c) => [c.id, c.mm]));
      expect(cut(sa)).toEqual({ reel: 98, guide: 66.5, dancer: 60.5, pivot: 40 });
    });

    it('con 6 mm, dos calzas regresan tambores y brazo tensor a la altura de la película', () => {
      expect(a6.shims).toEqual({ reel: 0.5, arm: 1, cup: 0 });
      expect(a6.reelLift).toBe(0);
      expect(am.shims).toEqual({ reel: 0, arm: 0, cup: 0 });
      expect(a6.deckBearingTopY).toBeCloseTo(am.deckBearingTopY, 6);
      expect(a6.pivotStack.armY[0]).toBeCloseTo(am.pivotStack.armY[0], 6);
      expect(a6.pivotStack.bossTopY).toBeCloseTo(am.pivotStack.bossTopY, 6);
      expect(a6.pivotStack.magnetFaceY - a6.as5600.y).toBeCloseTo(am.pivotStack.magnetFaceY - am.as5600.y, 6);
      const pm = reelsPrintedParts(p, d, {}, am);
      const pa = reelsPrintedParts(p, d, {}, a6);
      expect(pa.map((q) => q.id)).toEqual([...pm.map((q) => q.id), 'I17', 'I18']);
      for (const q of pm) expect(pa.find((x) => x.id === q.id)!.bboxMm, q.id).toEqual(q.bboxMm);
    });

    it('en acrílico nada entra a presión: ranuras 0,3 mm más anchas y 1 mm más largas, 608 y ejes deslizantes', () => {
      expect(sa.fit.acrossMm).toBe(0.3);
      expect(sa.fit.alongMm).toBe(1);
      // torres en el piso y en la contracubierta; paredes de 3 mm; ninguna del ancho justo
      expect(dims(sa, 'E01')).toContainEqual([5.3, 9]);
      expect(dims(sa, 'E03')).toContainEqual([5.3, 9]);
      expect(dims(s6, 'E01')).toContainEqual([6.3, 9]);
      expect(dims(sa, 'E01').some(([w]) => w === 3.3)).toBe(true);
      expect(dims(sa, 'E01').some(([w]) => w === 3 || w === 5)).toBe(false);
      // el marco y los topes de la fuente de MDF que ya están cortados también entran: ranura de 5,5 + 0,3
      expect(dims(sa, 'E01')).toContainEqual([5.8, 13]);
      const near = (x: number, v: number, tol = 0.05) => Math.abs(x - v) < tol;
      expect(dims(sa, 'E02').some(([w, h]) => near(w, 22.1) && near(h, 22.1))).toBe(true);
      expect(dims(sa, 'E06').some(([w, h]) => near(w, 22.1) && near(h, 22.1))).toBe(true);
      expect(dims(sa, 'E02').some(([w, h]) => near(w, 8) && near(h, 8))).toBe(true);
    });

    it('los pasos dicen cómo armarla sin forzar el acrílico, con sus piezas nuevas y sin cola blanca', () => {
      for (const s of [sa, s6]) {
        expect(s.steps).toHaveLength(12);
        const all = s.steps.flatMap((x) => x.text).join(' ');
        expect(all).not.toMatch(/a presión|cola blanca/i);
        expect(all).toMatch(/cemento para acrílico/);
        expect(s.steps.flatMap((x) => x.parts)).not.toContain('glue-wood');
        const named = new Set(s.steps.flatMap((x) => x.parts));
        for (const part of s.parts.filter((x) => x.frames.length)) expect(named.has(part.id), part.id).toBe(true);
      }
      // 5 mm: limar las pestañas de arriba de las paredes y el separador de la copa
      expect(sa.steps[3].text.join(' ')).toMatch(/limar 1 mm/);
      expect(sa.steps[4].parts).toContain('I19');
      // 6 mm: las calzas
      expect(s6.steps[5].parts).toContain('I17');
      expect(s6.steps[6].parts).toContain('I18');
    });
  });
});
