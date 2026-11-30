import { describe, expect, it } from 'vitest';
import Module from 'manifold-3d';
import { deriveProject } from '../core/project';
import { reelsDemoProject } from '../core/video';
import { buildReelsAssembly } from '../mech/assembly';
import { BED_MM, LENS_SEAT_MM, printPlate, reelsPrintedParts, stlName } from './printed';

const p = reelsDemoProject();
const d = deriveProject(p);

describe('piezas impresas de la mesa de dos tambores (ADR-0012)', () => {
  it('cada una es un sólido cerrado, cabe en una cama de 256 mm y pesa lo que dice su estimado', async () => {
    const mf = await Module();
    mf.setup();
    const parts = reelsPrintedParts(p, d);
    expect(parts.map((x) => x.id)).toEqual(Array.from({ length: 16 }, (_, i) => `I${String(i + 1).padStart(2, '0')}`));
    for (const part of parts) {
      const m = part.build(mf);
      expect(m.status(), part.id).toBe('NoError');
      expect(m.isEmpty(), part.id).toBe(false);
      const b = m.boundingBox();
      const size = [0, 1, 2].map((k) => b.max[k] - b.min[k]);
      for (const s of size) expect(s, part.id).toBeLessThanOrEqual(256);
      // apoyada en la cama
      expect(b.min[2], part.id).toBeCloseTo(0, 3);
      // el volumen estimado a mano (para la lista de compras) queda a ±30 % del sólido real
      const v = m.volume() / 1000;
      expect(Math.abs(v - part.solidCm3) / v, `${part.id}: ${v.toFixed(1)} frente a ${part.solidCm3.toFixed(1)} cm³`).toBeLessThan(0.3);
      m.delete();
    }
  });

  it('cada STL trae todas las copias que van, en una cama de 220 mm, y su nombre dice cuántas', async () => {
    const mf = await Module();
    mf.setup();
    const parts = reelsPrintedParts(p, d);
    expect(parts.reduce((s, x) => s + x.qty, 0)).toBe(28);
    for (const part of parts) {
      expect(part.file, part.id).toMatch(new RegExp(`^${part.id}-[a-z0-9-]+-${part.qty}-piezas?\\.stl$`));
      const one = part.build(mf);
      const plate = printPlate(mf, part);
      const b = plate.boundingBox();
      for (const k of [0, 1]) expect(b.max[k] - b.min[k], part.id).toBeLessThanOrEqual(BED_MM);
      expect(b.min[2], part.id).toBeCloseTo(0, 3);
      expect(plate.decompose().length, part.id).toBeGreaterThanOrEqual(part.qty);
      expect(plate.volume(), part.id).toBeCloseTo(part.qty * one.volume(), 0);
      one.delete();
      plate.delete();
    }
    expect(stlName(parts[0], 1)).toBe('I01-nucleo-tambor-1-pieza.stl');
  });

  it('el núcleo del tambor tiene el diámetro del modelo y el boss que apoya en el 608', async () => {
    const mf = await Module();
    mf.setup();
    const core = reelsPrintedParts(p, d).find((x) => x.id === 'I01')!;
    const m = core.build(mf);
    const b = m.boundingBox();
    expect(b.max[0] - b.min[0]).toBeCloseTo(2 * d.reels!.design.geometry.coreR, 1);
    // alto = luz entre bridas + boss sobre la pista interior
    expect(b.max[2]).toBeCloseTo(core.bboxMm[2], 1);
    m.delete();
  });

  it('la cuna I13 sienta el cuerpo fijo de la YN50 en el eje de la película, se apoya en la pared y no choca con la mesa', async () => {
    const mf = await Module();
    mf.setup();
    const a = buildReelsAssembly(p, d);
    const part = reelsPrintedParts(p, d, {}, a).find((x) => x.id === 'I13')!;
    // de vuelta a las coordenadas de la mesa: x a lo ancho, y hacia arriba desde la cubierta, z hacia la pantalla
    const cradle = part.build(mf).translate([0, 0, -40]).rotate([0, 90, 0]);
    const fm = a.filmMid;
    const mount = p.optics.filmToLensMm - 5;
    const barrel = (dia: number, z0: number, z1: number, dy = 0) => mf.Manifold.cylinder(z1 - z0, dia / 2, dia / 2, 256).translate([0, fm + dy, z0]);
    const hits = (m: InstanceType<typeof mf.Manifold>) => cradle.intersect(m).volume();
    // el cuerpo fijo (de 9 a 25 mm de la montura) toca la V justo con su eje en el de la película
    expect(hits(barrel(LENS_SEAT_MM - 0.1, mount + 9, mount + 25))).toBeLessThan(0.5);
    expect(hits(barrel(LENS_SEAT_MM + 0.4, mount + 9, mount + 25))).toBeGreaterThan(2);
    // con un cuerpo de 70 o de 74 mm el eje baja o sube 1,4 mm y sigue apoyado en los dos flancos
    for (const dia of [70, 74]) {
      const dy = ((dia - LENS_SEAT_MM) / 2) * Math.SQRT2;
      expect(Math.abs(dy)).toBeLessThan(1.5);
      expect(hits(barrel(dia - 0.1, mount + 9, mount + 25, dy)), `Ø${dia}`).toBeLessThan(0.5);
      expect(hits(barrel(dia + 0.4, mount + 9, mount + 25, dy)), `Ø${dia}`).toBeGreaterThan(2);
    }
    // la lente entera a su diámetro máximo (Ø74 × 60, más 12 mm de bayoneta detrás de la montura) solo toca la V
    expect(hits(barrel(74, mount + 25.5, mount + 60, 1.5))).toBe(0);
    expect(hits(barrel(74, mount, mount + 8.5, 1.5))).toBe(0);
    expect(hits(barrel(48, mount - 12, mount, 1.5))).toBe(0);
    // el talón llega a la pared de acrílico y la cuna no se mete en la cubierta ni en la pared
    const B = a.base;
    const b = cradle.boundingBox();
    expect(b.min[2]).toBeCloseTo(6, 3);
    const box = (x0: number, x1: number, y0: number, y1: number, z0: number, z1: number) => mf.Manifold.cube([x1 - x0, y1 - y0, z1 - z0]).translate([x0, y0, z0]);
    const wallFace = B.z1 - B.inset;
    expect(hits(box(-60, 60, -B.deckT, 0, B.z1 - 60, B.z1))).toBeLessThan(1); // solo las espigas, que aquí son agujeros
    expect(hits(box(-60, 60, -60, -B.deckT, wallFace - 3, wallFace))).toBe(0);
    expect(hits(box(-60, 60, -39, -33, wallFace, wallFace + 0.2))).toBeGreaterThan(80 * 6 * 0.2 * 0.99);
    // las espigas, al tope de adelante de sus ranuras (centro de la ranura + 3,2 mm), entran en sus agujeros
    for (const q of a.lensPegs) {
      const peg = mf.Manifold.cylinder(18, 2.9, 2.9, 64).rotate([90, 0, 0]).translate([q.x - a.gate.x, 4, q.y + 3.2]);
      expect(hits(peg)).toBe(0);
    }
  });
});
