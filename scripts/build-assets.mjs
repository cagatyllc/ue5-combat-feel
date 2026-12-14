/**
 * ue5-combat-feel
 * Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
 * Licensed under the MIT License. See LICENSE in the project root.
 *
 * Draws the SVG images in assets/ for the README. The charts are not
 * hand-made: they come from Tests/Samples.cpp, which runs the plugin's own
 * math, so if the behaviour changes the pictures change with it.
 *
 *   cmake -S Tests -B build && cmake --build build
 *   node scripts/build-assets.mjs build/combatfeel_samples
 */

import { execFileSync } from "node:child_process";
import { mkdirSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const ROOT = join(dirname(fileURLToPath(import.meta.url)), "..");
const OUT = join(ROOT, "assets");
mkdirSync(OUT, { recursive: true });

const samplesBinary = resolve(process.argv[2] ?? join(ROOT, "build", "combatfeel_samples"));
const data = JSON.parse(execFileSync(samplesBinary, { encoding: "utf8" }));

// Same dark palette as my other repos, with a red that borrows from TORA.
const C = {
  bg: "#0d1117",
  bg2: "#161b2e",
  panel: "#11182a",
  line: "#2a3350",
  grid: "#1c2438",
  text: "#e6edf3",
  muted: "#8b98b8",
  red: "#ff5c5c",
  sun: "#c2362f",
  amber: "#f2cc60",
  mint: "#91EAE4",
  blue: "#86A8E7",
  violet: "#7F7FD5",
  green: "#7ee787",
};

const MONO = `ui-monospace, SFMono-Regular, Menlo, Consolas, 'DejaVu Sans Mono', 'Liberation Mono', monospace`;
const SANS = `-apple-system, 'Segoe UI', Helvetica, Arial, sans-serif`;

const esc = (s) => String(s).replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
const r1 = (n) => Math.round(n * 10) / 10;

function svg(width, height, body, title) {
  return `<svg xmlns="http://www.w3.org/2000/svg" width="${width}" height="${height}" viewBox="0 0 ${width} ${height}" role="img" aria-label="${esc(title)}">
<title>${esc(title)}</title>
${body}
</svg>
`;
}

function text(x, y, value, { size = 14, fill = C.text, weight = 400, anchor = "start", font = SANS, extra = "" } = {}) {
  return `<text x="${r1(x)}" y="${r1(y)}" font-family="${font}" font-size="${size}" font-weight="${weight}" fill="${fill}" text-anchor="${anchor}"${extra}>${esc(value)}</text>`;
}

function background(width, height) {
  return `<defs>
  <linearGradient id="bg" x1="0" y1="0" x2="1" y2="1">
    <stop offset="0" stop-color="${C.bg}"/>
    <stop offset="1" stop-color="${C.bg2}"/>
  </linearGradient>
</defs>
<rect width="${width}" height="${height}" rx="16" fill="url(#bg)"/>
<rect x="0.5" y="0.5" width="${width - 1}" height="${height - 1}" rx="16" fill="none" stroke="${C.line}"/>`;
}

function polyline(points, stroke, width = 2.5, extra = "") {
  const d = points.map(([x, y], i) => `${i ? "L" : "M"}${r1(x)},${r1(y)}`).join(" ");
  return `<path d="${d}" fill="none" stroke="${stroke}" stroke-width="${width}" stroke-linejoin="round" stroke-linecap="round"${extra}/>`;
}

/** Lock-on reticle: a ring with four ticks and a diamond in the middle. */
function reticle(cx, cy, radius, color = C.red) {
  const t = radius * 0.55;
  const ticks = [
    [cx, cy - radius - t, cx, cy - radius + t * 0.35],
    [cx, cy + radius - t * 0.35, cx, cy + radius + t],
    [cx - radius - t, cy, cx - radius + t * 0.35, cy],
    [cx + radius - t * 0.35, cy, cx + radius + t, cy],
  ]
    .map(([x0, y0, x1, y1]) => `<line x1="${r1(x0)}" y1="${r1(y0)}" x2="${r1(x1)}" y2="${r1(y1)}" stroke="${color}" stroke-width="${r1(radius * 0.16)}" stroke-linecap="round"/>`)
    .join("");
  const d = radius * 0.32;
  return `<g filter="url(#glow)"><circle cx="${r1(cx)}" cy="${r1(cy)}" r="${r1(radius)}" fill="none" stroke="${color}" stroke-width="${r1(radius * 0.16)}"/>${ticks}</g>
<path d="M${r1(cx)},${r1(cy - d)} L${r1(cx + d)},${r1(cy)} L${r1(cx)},${r1(cy + d)} L${r1(cx - d)},${r1(cy)} Z" fill="#fff"/>`;
}

const glowFilter = `<defs><filter id="glow" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="4" result="b"/><feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge></filter></defs>`;

// ---------------------------------------------------------------- banner

function banner() {
  const W = 1280;
  const H = 400;
  const sunX = 1000;
  const sunY = 200;

  // Sparks flying out of the impact, from a fixed seed so the file never changes.
  let seed = 7;
  const rand = () => ((seed = (seed * 16807) % 2147483647) / 2147483647);
  let sparks = "";
  for (let i = 0; i < 26; i++) {
    const angle = -2.3 + rand() * 2.0;
    const inner = 30 + rand() * 30;
    const outer = inner + 25 + rand() * 70;
    const x0 = sunX + 40 + Math.cos(angle) * inner;
    const y0 = sunY - 30 + Math.sin(angle) * inner;
    const x1 = sunX + 40 + Math.cos(angle) * outer;
    const y1 = sunY - 30 + Math.sin(angle) * outer;
    const color = i % 3 === 0 ? C.amber : "#ffffff";
    sparks += `<line x1="${r1(x0)}" y1="${r1(y0)}" x2="${r1(x1)}" y2="${r1(y1)}" stroke="${color}" stroke-width="${r1(1 + rand() * 2)}" stroke-linecap="round" opacity="${r1(0.5 + rand() * 0.5)}"/>`;
  }

  const chips = ["Lock-on", "Hit stop", "Trauma shake", "Hit reactions"];
  let chipX = 72;
  let chipRow = "";
  for (const chip of chips) {
    const w = chip.length * 9.2 + 30;
    chipRow += `<rect x="${chipX}" y="262" width="${r1(w)}" height="34" rx="17" fill="${C.panel}" stroke="${C.line}"/>`;
    chipRow += text(chipX + w / 2, 284, chip, { size: 15, fill: C.text, anchor: "middle", weight: 600 });
    chipX += w + 12;
  }

  const body = `${background(W, H)}
${glowFilter}
<defs>
  <radialGradient id="sun" cx="0.5" cy="0.5" r="0.5">
    <stop offset="0" stop-color="${C.sun}" stop-opacity="0.95"/>
    <stop offset="0.7" stop-color="${C.sun}" stop-opacity="0.55"/>
    <stop offset="1" stop-color="${C.sun}" stop-opacity="0"/>
  </radialGradient>
  <linearGradient id="slash" x1="0" y1="1" x2="1" y2="0">
    <stop offset="0" stop-color="#fff" stop-opacity="0"/>
    <stop offset="0.55" stop-color="#fff" stop-opacity="0.95"/>
    <stop offset="1" stop-color="#fff" stop-opacity="0"/>
  </linearGradient>
</defs>
<circle cx="${sunX}" cy="${sunY}" r="150" fill="url(#sun)"/>
<g opacity="0.35" stroke="${C.grid}">${Array.from({ length: 12 }, (_, i) => `<line x1="${700 + i * 50}" y1="20" x2="${700 + i * 50}" y2="380"/>`).join("")}</g>
<path d="M 820 330 L 1190 70" stroke="url(#slash)" stroke-width="7" stroke-linecap="round" filter="url(#glow)"/>
${sparks}
${reticle(sunX + 40, sunY - 30, 46)}
${text(72, 150, "ue5-combat-feel", { size: 62, weight: 800 })}
${text(74, 200, "Souls-like lock-on and hit feel for Unreal Engine 5", { size: 24, fill: C.muted })}
${text(74, 232, "C++ plugin · Blueprint friendly · tested math", { size: 17, fill: C.muted, font: MONO })}
${chipRow}`;
  return svg(W, H, body, "ue5-combat-feel: souls-like lock-on and hit feel for Unreal Engine 5");
}

// ---------------------------------------------------------------- lock-on scene

function lockOnScene() {
  const { enemies, best, maxDistance, maxAngle } = data.lockOn;
  const W = 900;
  const H = 580;
  const scale = 0.18;
  const px = 330;
  const py = 480;
  // Unreal X (forward) points up the image, Y (right) points right.
  const toScreen = (x, y) => [px + y * scale, py - x * scale];

  const half = (maxAngle * Math.PI) / 180;
  const radius = maxDistance * scale;
  const [lx, ly] = [px - Math.sin(half) * radius, py - Math.cos(half) * radius];
  const [rx, ry] = [px + Math.sin(half) * radius, py - Math.cos(half) * radius];
  const cone = `<path d="M${px},${py} L${r1(lx)},${r1(ly)} A${radius},${radius} 0 0 1 ${r1(rx)},${r1(ry)} Z" fill="${C.red}" fill-opacity="0.07" stroke="${C.red}" stroke-opacity="0.45" stroke-dasharray="6 6"/>`;

  let marks = "";
  enemies.forEach((enemy, index) => {
    const [x, y] = toScreen(enemy.x, enemy.y);
    const picked = index === best;
    const rejected = enemy.score < 0;
    const color = picked ? C.red : rejected ? C.muted : C.text;
    marks += `<circle cx="${r1(x)}" cy="${r1(y)}" r="9" fill="${rejected ? "none" : C.panel}" stroke="${color}" stroke-width="2.5"${rejected ? ' stroke-dasharray="3 3"' : ""}/>`;
    if (picked) {
      marks += reticle(x, y, 20);
    }
    const label = rejected ? (enemy.x < 0 ? "behind you" : "too far") : `score ${enemy.score.toFixed(2)}`;
    const lx2 = x + (picked ? 34 : 16);
    marks += text(lx2, y - 2, enemy.name, { size: 15, weight: 700, fill: color });
    marks += text(lx2, y + 16, label, { size: 13, fill: picked ? C.red : C.muted, font: MONO });
  });

  const legendX = 640;
  const legend = [
    text(legendX, 70, "How a target is picked", { size: 18, weight: 700 }),
    text(legendX, 100, `Cone: ${maxAngle}° each side`, { size: 14, fill: C.muted }),
    text(legendX, 122, `Range: ${maxDistance / 100} m`, { size: 14, fill: C.muted }),
    text(legendX, 152, "score = mix of", { size: 14, fill: C.muted }),
    text(legendX + 12, 174, "how centred it is (65%)", { size: 14, fill: C.text }),
    text(legendX + 12, 196, "how close it is (35%)", { size: 14, fill: C.text }),
    text(legendX, 226, "+ priority, for bosses", { size: 14, fill: C.muted }),
    text(legendX, 266, "Scores come from", { size: 13, fill: C.muted }),
    text(legendX, 284, "TargetSelection.h", { size: 13, fill: C.mint, font: MONO }),
  ].join("\n");

  const body = `${background(W, H)}
${glowFilter}
${text(40, 50, "Lock-on, seen from above", { size: 22, weight: 700 })}
${cone}
<line x1="${px}" y1="${py}" x2="${px}" y2="${r1(py - radius - 30)}" stroke="${C.line}" stroke-dasharray="2 6"/>
${marks}
<path d="M${px},${py - 16} L${px + 11},${py + 10} L${px},${py + 4} L${px - 11},${py + 10} Z" fill="${C.mint}"/>
${text(px + 18, py + 8, "You", { size: 15, weight: 700, fill: C.mint })}
${legend}`;
  return svg(W, H, body, "Top-down lock-on scene: targets inside the camera cone get a score and the best one is locked");
}

// ---------------------------------------------------------------- charts

function chartFrame({ x, y, w, h, xMax, yMin, yMax, xTicks, yTicks, xLabel, yFormat = (v) => v }) {
  const sx = (v) => x + (v / xMax) * w;
  const sy = (v) => y + h - ((v - yMin) / (yMax - yMin)) * h;
  let out = `<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${C.panel}" stroke="${C.line}" rx="8"/>`;
  for (const t of yTicks) {
    out += `<line x1="${x}" y1="${r1(sy(t))}" x2="${x + w}" y2="${r1(sy(t))}" stroke="${C.grid}"/>`;
    out += text(x - 10, sy(t) + 4, yFormat(t), { size: 12, fill: C.muted, anchor: "end", font: MONO });
  }
  for (const t of xTicks) {
    out += text(sx(t), y + h + 20, t, { size: 12, fill: C.muted, anchor: "middle", font: MONO });
  }
  out += text(x + w, y + h + 40, xLabel, { size: 12, fill: C.muted, anchor: "end" });
  return { out, sx, sy };
}

function hitStopChart() {
  const { step, single, combo } = data.hitStop;
  const W = 900;
  const H = 430;
  const ms = (i) => i * step * 1000;
  const frame = chartFrame({
    x: 80, y: 70, w: 780, h: 250, xMax: ms(single.length - 1), yMin: 0, yMax: 1,
    xTicks: [0, 100, 200, 300, 400], yTicks: [0, 0.25, 0.5, 0.75, 1], xLabel: "real time (ms)",
    yFormat: (v) => `${Math.round(v * 100)}%`,
  });
  const { sx, sy } = frame;
  const singleLine = polyline(single.map((v, i) => [sx(ms(i)), sy(v)]), C.red, 3);
  const comboLine = polyline(combo.map((v, i) => [sx(ms(i)), sy(v)]), C.mint, 3, ' stroke-dasharray="7 5"');

  const secondHit = sx(ms(45));
  const body = `${background(W, H)}
${text(40, 44, "Hit stop: how fast the actor's clock runs", { size: 22, weight: 700 })}
${frame.out}
${singleLine}
${comboLine}
<line x1="${r1(secondHit)}" y1="70" x2="${r1(secondHit)}" y2="320" stroke="${C.mint}" stroke-opacity="0.5"/>
${text(secondHit + 8, 92, "second hit lands", { size: 13, fill: C.mint })}
${text(sx(20), sy(0) - 12, "hold", { size: 13, fill: C.muted })}
${text(sx(222), sy(0.5), "← blend out", { size: 13, fill: C.muted })}
<rect x="80" y="${H - 42}" width="18" height="4" fill="${C.red}"/>
${text(106, H - 36, "one heavy hit: 120 ms hold, 80 ms ease back", { size: 13, fill: C.text })}
<rect x="470" y="${H - 42}" width="18" height="4" fill="${C.mint}"/>
${text(496, H - 36, "two light hits: the second re-freezes, nothing stacks", { size: 13, fill: C.text })}`;
  return svg(W, H, body, "Hit stop chart: time dilation drops to 1% for the hold and eases back to 100%");
}

function shakeChart() {
  const { step, trauma, yaw, maxYaw } = data.shake;
  const kick = data.kick;
  const W = 900;
  const H = 570;
  const s = (i) => i * step;

  const top = chartFrame({
    x: 80, y: 70, w: 780, h: 150, xMax: s(trauma.length - 1), yMin: 0, yMax: 1,
    xTicks: [], yTicks: [0, 0.5, 1], xLabel: "",
  });
  const traumaArea = `<path d="M${top.sx(0)},${top.sy(0)} ${trauma.map((v, i) => `L${r1(top.sx(s(i)))},${r1(top.sy(v))}`).join(" ")} L${r1(top.sx(s(trauma.length - 1)))},${top.sy(0)} Z" fill="${C.amber}" fill-opacity="0.18"/>`;
  const traumaLine = polyline(trauma.map((v, i) => [top.sx(s(i)), top.sy(v)]), C.amber, 2.5);
  const shakeLine = polyline(trauma.map((v, i) => [top.sx(s(i)), top.sy(v * v)]), C.red, 2.5, ' stroke-dasharray="6 4"');

  const yLimit = Math.ceil(maxYaw * 0.5 * 10) / 10;
  const mid = chartFrame({
    x: 80, y: 250, w: 780, h: 120, xMax: s(yaw.length - 1), yMin: -yLimit, yMax: yLimit,
    xTicks: [0, 0.25, 0.5, 0.75, 1, 1.25].filter((t) => t <= s(yaw.length - 1) + 1e-9), yTicks: [-yLimit, 0, yLimit], xLabel: "seconds",
    yFormat: (v) => `${v}°`,
  });
  const yawLine = polyline(yaw.map((v, i) => [mid.sx(s(i)), mid.sy(v)]), C.blue, 2);

  const kickMax = Math.max(...kick.series.flatMap((k) => k.values));
  const bottom = chartFrame({
    x: 80, y: 440, w: 780, h: 74, xMax: kick.step * (kick.series[0].values.length - 1), yMin: -0.5, yMax: Math.ceil(kickMax),
    xTicks: [], yTicks: [0, Math.ceil(kickMax)], xLabel: "",
    yFormat: (v) => `${v}°`,
  });
  const kickColors = [C.violet, C.red, C.mint];
  const kickLines = kick.series
    .map((k, n) => polyline(k.values.map((v, i) => [bottom.sx(i * kick.step), bottom.sy(v)]), kickColors[n], 2.2))
    .join("\n");
  const kickLegend = kick.series
    .map((k, n) => `<rect x="${560 + n * 105}" y="${H - 36}" width="14" height="4" fill="${kickColors[n]}"/>` + text(580 + n * 105, H - 30, `damping ${k.damping}`, { size: 12, fill: C.text }))
    .join("");

  const hitMarks = data.shake.hits
    .map((t) => `<line x1="${r1(top.sx(t))}" y1="70" x2="${r1(top.sx(t))}" y2="370" stroke="${C.text}" stroke-opacity="0.25" stroke-dasharray="3 4"/>`)
    .join("");

  const body = `${background(W, H)}
${text(40, 44, "Camera shake: trauma in, smooth wobble out", { size: 22, weight: 700 })}
${top.out}
${mid.out}
${bottom.out}
${hitMarks}
${traumaArea}
${traumaLine}
${shakeLine}
${yawLine}
${kickLines}
${text(92, 90, "trauma", { size: 13, fill: C.amber, weight: 700 })}
${text(152, 90, "shake = trauma²", { size: 13, fill: C.red, weight: 700 })}
${text(92, 270, "yaw offset (noise × shake × max)", { size: 13, fill: C.blue, weight: 700 })}
${text(80, 430, "directional kick after one hit, first 0.75 s", { size: 13, fill: C.text, weight: 700 })}
${text(80, H - 30, "Two hits: 0.8 trauma, then 0.45 at 0.45 s.", { size: 12, fill: C.muted })}
${kickLegend}`;
  return svg(W, H, body, "Camera shake charts: trauma decays, shake is trauma squared, and a spring kick settles back");
}

// ---------------------------------------------------------------- hit sides

function hitSides() {
  const W = 900;
  const H = 420;
  const cx = 250;
  const cy = 215;
  const R = 150;
  const sector = (from, to, color, label, lx, ly) => {
    // Angles measured clockwise from "up" (the way the victim faces).
    const p = (deg) => {
      const a = ((deg - 90) * Math.PI) / 180;
      return [cx + Math.cos(a) * R, cy + Math.sin(a) * R];
    };
    const [x0, y0] = p(from);
    const [x1, y1] = p(to);
    return `<path d="M${cx},${cy} L${r1(x0)},${r1(y0)} A${R},${R} 0 0 1 ${r1(x1)},${r1(y1)} Z" fill="${color}" fill-opacity="0.16" stroke="${color}" stroke-opacity="0.6"/>` +
      text(lx, ly, label, { size: 16, weight: 700, fill: color, anchor: "middle" });
  };

  const body = `${background(W, H)}
${text(40, 44, "Hit reactions by side", { size: 22, weight: 700 })}
${sector(-45, 45, C.red, "Front", cx, cy - 95)}
${sector(45, 135, C.amber, "Right", cx + 100, cy + 5)}
${sector(135, 225, C.blue, "Back", cx, cy + 108)}
${sector(225, 315, C.mint, "Left", cx - 100, cy + 5)}
<circle cx="${cx}" cy="${cy}" r="22" fill="${C.panel}" stroke="${C.text}" stroke-width="2"/>
<path d="M${cx},${cy - 34} L${cx + 9},${cy - 18} L${cx - 9},${cy - 18} Z" fill="${C.text}"/>
${text(cx + 168, cy - 132, "FrontArc = 90°", { size: 13, fill: C.muted, font: MONO })}
${text(480, 110, "The attacker's position around the victim", { size: 16, weight: 700 })}
${text(480, 134, "picks one of four montages from the profile.", { size: 16, fill: C.muted })}
${text(480, 178, "GetHitSide(victim facing, to attacker)", { size: 14, fill: C.mint, font: MONO })}
${text(480, 222, "· height is ignored, so jump attacks still read", { size: 14, fill: C.text })}
${text(480, 246, "· widen FrontArc if side reactions play too often", { size: 14, fill: C.text })}
${text(480, 270, "· an empty slot falls back to the Front montage", { size: 14, fill: C.text })}
${text(480, 294, "· knockback pushes along the blow, away from the attacker", { size: 14, fill: C.text })}`;
  return svg(W, H, body, "Hit reaction sides: front, right, back and left quarters around the victim");
}

// ---------------------------------------------------------------- architecture

function architecture() {
  const W = 900;
  const H = 440;
  const box = (x, y, w, h, title, lines, color) =>
    `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="10" fill="${C.panel}" stroke="${color}" stroke-opacity="0.8"/>` +
    text(x + 14, y + 26, title, { size: 14, weight: 700, fill: color, font: MONO }) +
    lines.map((l, i) => text(x + 14, y + 48 + i * 19, l, { size: 13, fill: C.muted })).join("");
  const arrow = (x0, y0, x1, y1) =>
    `<line x1="${x0}" y1="${y0}" x2="${x1}" y2="${y1}" stroke="${C.line}" stroke-width="2" marker-end="url(#arrow)"/>`;

  const body = `${background(W, H)}
<defs><marker id="arrow" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 Z" fill="${C.muted}"/></marker></defs>
${text(40, 44, "What's in the box", { size: 22, weight: 700 })}
${box(40, 70, 250, 100, "ULockOnComponent", ["on the player", "picks, keeps, switches", "turns the camera"], C.red)}
${box(40, 200, 250, 82, "ULockOnTargetComponent", ["on each enemy, at a socket", "reticle events for UI"], C.red)}
${box(330, 135, 220, 82, "ULockOnSubsystem", ["registry of targets", "per world"], C.muted)}
${box(40, 320, 250, 82, "UCombatFeelProfile", ["one data asset per", "kind of hit"], C.amber)}
${box(330, 320, 220, 82, "PlayImpact(...)", ["UCombatFeelLibrary", "call it when a hit lands"], C.amber)}
${box(600, 70, 260, 82, "UHitStopSubsystem", ["freezes attacker and victim", "via CustomTimeDilation"], C.mint)}
${box(600, 172, 260, 82, "UCombatCameraModifier", ["trauma shake + spring kick", "intensity slider ready"], C.mint)}
${box(600, 274, 260, 128, "Victim and player", ["reaction montage by side", "knockback", "rumble, sound, Niagara"], C.mint)}
${arrow(290, 120, 330, 165)}
${arrow(290, 240, 330, 190)}
${arrow(290, 361, 330, 361)}
${arrow(550, 345, 600, 111)}
${arrow(550, 355, 600, 213)}
${arrow(550, 365, 600, 338)}
${text(330, 270, "All the math lives in CombatMath/,", { size: 12, fill: C.muted })}
${text(330, 288, "plain C++ with its own tests.", { size: 12, fill: C.muted })}`;
  return svg(W, H, body, "Plugin architecture: lock-on components and a registry, and PlayImpact driving hit stop, camera and reactions");
}

const files = {
  "banner.svg": banner(),
  "lock-on.svg": lockOnScene(),
  "hit-stop.svg": hitStopChart(),
  "camera-shake.svg": shakeChart(),
  "hit-sides.svg": hitSides(),
  "architecture.svg": architecture(),
};

for (const [name, content] of Object.entries(files)) {
  writeFileSync(join(OUT, name), content);
  console.log(`wrote assets/${name}`);
}
