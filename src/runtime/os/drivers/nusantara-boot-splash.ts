/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * PHASE 218 — Bounded NUSANTARA OS early framebuffer splash renderer.
 *
 * This composes a small procedural emblem into an already mapped surface.
 * It does not discover, map, reserve, or enable a physical framebuffer.
 */
import { LinearFramebufferSurface, type RgbColor } from './linear-framebuffer-surface.js';

const NAVY: RgbColor = { red: 9, green: 15, blue: 29 };
const NAVY_LIGHT: RgbColor = { red: 36, green: 52, blue: 81 };
const GOLD: RgbColor = { red: 214, green: 168, blue: 79 };
const GOLD_LIGHT: RgbColor = { red: 255, green: 240, blue: 176 };
const RED: RgbColor = { red: 197, green: 43, blue: 59 };
const WHITE: RgbColor = { red: 248, green: 250, blue: 252 };

function line(
  surface: LinearFramebufferSurface,
  x0: number, y0: number, x1: number, y1: number,
  color: RgbColor, thickness = 1,
): void {
  let dx = Math.abs(x1 - x0);
  const sx = x0 < x1 ? 1 : -1;
  let dy = -Math.abs(y1 - y0);
  const sy = y0 < y1 ? 1 : -1;
  let error = dx + dy;
  for (;;) {
    surface.fillRect(x0 - Math.floor(thickness / 2), y0 - Math.floor(thickness / 2),
      thickness, thickness, color);
    if (x0 === x1 && y0 === y1) break;
    const twice = 2 * error;
    if (twice >= dy) { error += dy; x0 += sx; }
    if (twice <= dx) { error += dx; y0 += sy; }
  }
}

function outlineRect(
  surface: LinearFramebufferSurface, x: number, y: number,
  width: number, height: number, color: RgbColor, thickness: number,
): void {
  surface.fillRect(x, y, width, thickness, color);
  surface.fillRect(x, y + height - thickness, width, thickness, color);
  surface.fillRect(x, y, thickness, height, color);
  surface.fillRect(x + width - thickness, y, thickness, height, color);
}

/**
 * Draws a resolution-independent boot identity on a caller-provided surface.
 * Returns false for surfaces too small to present the mark legibly.
 */
/**
 * Draw one deterministic loading-animation frame. The boot loop supplies the
 * frame counter; this routine owns no timer, scheduler, or hardware mapping.
 * The two red/white dashes move in opposite directions and wrap continuously.
 */
export function drawNusantaraBootSplashFrame(
  surface: LinearFramebufferSurface,
  frame: number,
): boolean {
  if (!(surface instanceof LinearFramebufferSurface)) {
    throw new TypeError('Permukaan framebuffer NUSANTARA harus valid.');
  }
  if (!Number.isSafeInteger(frame) || frame < 0) {
    throw new RangeError('Nomor bingkai pemuatan harus bilangan bulat nonnegatif.');
  }
  const { width, height } = surface.config;
  if (width < 64 || height < 48) return false;
  const thickness = Math.max(1, Math.floor(Math.min(width, height) / 240));
  const trackWidth = Math.max(24, Math.min(width - 8, Math.floor(width * 0.28)));
  const segmentWidth = Math.max(6, Math.floor(trackWidth / 4));
  const left = Math.floor((width - trackWidth) / 2);
  const top = height - (thickness * 2 + 2) - Math.max(2, Math.floor(height * 0.04));
  surface.fillRect(left, top, trackWidth, thickness * 2 + 2, NAVY);

  const drawWrapped = (y: number, start: number, color: RgbColor): void => {
    const first = Math.min(segmentWidth, trackWidth - start);
    surface.fillRect(left + start, y, first, thickness, color);
    const rest = segmentWidth - first;
    if (rest > 0) surface.fillRect(left, y, rest, thickness, color);
  };
  const position = frame % trackWidth;
  const reverse = (trackWidth - position) % trackWidth;
  drawWrapped(top, position, RED);
  drawWrapped(top + thickness + 2, reverse, WHITE);
  return true;
}

/** Draws the static identity and the initial frame of its loading indicator. */
export function drawNusantaraBootSplash(surface: LinearFramebufferSurface): boolean {
  if (!(surface instanceof LinearFramebufferSurface)) {
    throw new TypeError('Permukaan framebuffer NUSANTARA harus valid.');
  }
  const { width, height } = surface.config;
  if (width < 64 || height < 48) return false;

  // Dark navy field with a restrained vertical gradient.
  for (let y = 0; y < height; y++) {
    const t = y / Math.max(1, height - 1);
    const mix = (a: number, b: number) => Math.round(a + (b - a) * t);
    surface.fillRect(0, y, width, 1, {
      red: mix(NAVY_LIGHT.red, NAVY.red),
      green: mix(NAVY_LIGHT.green, NAVY.green),
      blue: mix(NAVY_LIGHT.blue, NAVY.blue),
    });
  }

  const unit = Math.max(1, Math.floor(Math.min(width / 32, height / 24)));
  const emblem = 20 * unit;
  const left = Math.floor((width - emblem) / 2);
  const top = Math.max(3 * unit, Math.floor((height - emblem) / 2) - 2 * unit);
  const border = Math.max(1, Math.floor(unit / 2));

  // Rounded-corner approximation: framed square, intentionally clipped safely.
  outlineRect(surface, left, top, emblem, emblem, GOLD, border);
  outlineRect(surface, left + border * 2, top + border * 2,
    emblem - border * 4, emblem - border * 4, NAVY_LIGHT, border);

  const cx = left + 10 * unit;
  const y = top;
  const stroke = Math.max(1, Math.floor(unit * 0.55));

  // Stylized Indonesian arch / rising-sun motif echoing the supplied OS mark.
  line(surface, cx, y + 3 * unit, cx - 2 * unit, y + 5 * unit, GOLD_LIGHT, stroke);
  line(surface, cx - 2 * unit, y + 5 * unit, cx, y + 4 * unit, GOLD_LIGHT, stroke);
  line(surface, cx, y + 4 * unit, cx + 2 * unit, y + 5 * unit, GOLD_LIGHT, stroke);
  line(surface, cx + 2 * unit, y + 5 * unit, cx, y + 3 * unit, GOLD_LIGHT, stroke);
  line(surface, cx - 4 * unit, y + 7 * unit, cx - 7 * unit, y + 8 * unit, GOLD, stroke);
  line(surface, cx - 7 * unit, y + 8 * unit, cx - 3 * unit, y + 9 * unit, GOLD, stroke);
  line(surface, cx - 3 * unit, y + 9 * unit, cx, y + 8 * unit, GOLD, stroke);
  line(surface, cx, y + 8 * unit, cx + 3 * unit, y + 9 * unit, GOLD, stroke);
  line(surface, cx + 3 * unit, y + 9 * unit, cx + 7 * unit, y + 8 * unit, GOLD, stroke);
  line(surface, cx + 7 * unit, y + 8 * unit, cx + 4 * unit, y + 7 * unit, GOLD, stroke);

  // Central gateway and pillars.
  line(surface, cx - 4 * unit, y + 10 * unit, cx - 4 * unit, y + 15 * unit, GOLD_LIGHT, stroke);
  line(surface, cx + 4 * unit, y + 10 * unit, cx + 4 * unit, y + 15 * unit, GOLD_LIGHT, stroke);
  line(surface, cx - 4 * unit, y + 10 * unit, cx + 4 * unit, y + 10 * unit, GOLD, stroke);
  line(surface, cx - 2 * unit, y + 15 * unit, cx - 2 * unit, y + 12 * unit, GOLD, stroke);
  line(surface, cx - 2 * unit, y + 12 * unit, cx, y + 10 * unit, GOLD, stroke);
  line(surface, cx, y + 10 * unit, cx + 2 * unit, y + 12 * unit, GOLD, stroke);
  line(surface, cx + 2 * unit, y + 12 * unit, cx + 2 * unit, y + 15 * unit, GOLD, stroke);
  line(surface, cx - 6 * unit, y + 16 * unit, cx, y + 17 * unit, GOLD, stroke);
  line(surface, cx, y + 17 * unit, cx + 6 * unit, y + 16 * unit, GOLD, stroke);

  // Red-white national ribbon beneath the emblem.
  surface.fillRect(left + 3 * unit, top + 18 * unit, 14 * unit, Math.max(1, unit), RED);
  surface.fillRect(left + 3 * unit, top + 19 * unit, 14 * unit, Math.max(1, unit), WHITE);
  return drawNusantaraBootSplashFrame(surface, 0);
}
