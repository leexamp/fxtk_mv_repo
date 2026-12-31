// archetypes_c.js — BGA / rhythm-game optical archetypes (original compositions inspired by optical-plate BGA grammar).
import {
  clamp, lerp, prog, outExpo, inExpo, outBack, inCubic, easeInOut, pulse, TAU, rgba, hash, hash2,
  col, drawKinetic, setFont, bgLinear, textOf, karaokeBand,
} from './archetypes_common.js';

function bgaText(env, p) {
  if (p.textOverride !== undefined && p.textOverride !== null && p.textOverride !== '') return p.textOverride;
  return textOf(env, p.line, p.span, p.textOverride);
}

function drawKicker(g, text, x, y, pal, opts = {}) {
  if (!text) return;
  setFont(g, opts.size || 22, 'mono', 700, opts.spacing ?? 4);
  g.textAlign = opts.align || 'left';
  g.textBaseline = 'middle';
  g.fillStyle = opts.color || col(pal, 'sub');
  g.fillText(text, x, y);
}

function drawTrackedSerif(g, text, x, y, size, pal, opts = {}) {
  setFont(g, size, 'serif', opts.weight || 400, opts.spacing ?? 10);
  g.textAlign = opts.align || 'center';
  g.textBaseline = 'middle';
  g.fillStyle = opts.color || col(pal, 'text');
  g.fillText(text, x, y);
}

function drawMicroSpectrumBar(g, x, y, w, h, alpha = 0.85) {
  const grd = g.createLinearGradient(x, 0, x + w, 0);
  const stops = [
    [0.0, '#5B3BFF'], [0.14, '#2B6BFF'], [0.28, '#1FB6FF'], [0.40, '#2BE8B8'],
    [0.52, '#B8F24A'], [0.64, '#FFE14D'], [0.78, '#FF8A3D'], [0.9, '#FF3B5C'], [1.0, '#D92BFF'],
  ];
  for (const [p, c] of stops) grd.addColorStop(p, c);
  g.save(); g.globalAlpha *= alpha; g.fillStyle = grd; g.fillRect(x, y, w, h); g.restore();
}

export const ARCH_C = {
  // 1. Full-bleed optical material + elegant serif hero word
  optic_hero: (ctx, env, t, f, u, p) => {
    const g = ctx.g, pal = ctx.pal;
    const canvas = env.optics.render(p.opticMode ?? 0, t, { pal, seed: p.seed ?? 1, variant: p.variant ?? 0, k: u.k, f });
    g.drawImage(canvas, -60, -67, 2040, 1215);

    ctx.screenSpace(() => {
      let pos = p.textPos || 'center';
      const band = p.bandLine ?? -1;
      if (band >= 0 && pos === 'bottom') pos = 'center';
      let tx = 960, ty = 520, align = 'center';
      if (pos === 'left') { tx = 560; ty = 500; align = 'left'; }
      else if (pos === 'right') { tx = 1360; ty = 500; align = 'right'; }
      else if (pos === 'bottom') { tx = 960; ty = 830; }
      else if (pos === 'top') { tx = 960; ty = 205; }

      if (align === 'center') {
        const rg = g.createRadialGradient(tx, ty, 40, tx, ty, 820);
        rg.addColorStop(0, rgba(pal.bg, p.scrim ?? 0.42)); rg.addColorStop(1, rgba(pal.bg, 0));
        g.fillStyle = rg; g.fillRect(0, 0, 1920, 1080);
      } else {
        const scrW = 880;
        const scrX = align === 'left' ? 0 : 1920 - scrW;
        const lg = g.createLinearGradient(scrX, 0, scrX + scrW, 0);
        lg.addColorStop(0, rgba(pal.bg, p.scrim ?? 0.72)); lg.addColorStop(1, rgba(pal.bg, 0));
        g.fillStyle = lg; g.fillRect(scrX, 0, scrW, 1080);
      }

      const str = bgaText(env, p);
      if (str) {
        drawKinetic(g, str, t, {
          x: tx, y: ty, size: p.size || (str.length > 12 ? 128 : 176), maxW: p.maxW || (pos === 'center' ? 1580 : 780),
          align, role: p.role || 'serif', weight: p.weight ?? 400,
          spacingEm: p.spacingEm ?? (str.length < 4 && /[A-Z]/.test(str) ? 0.16 : 0.06),
          color: p.textColor || col(pal, 'text'), accent: col(pal, 'me'), accentIdx: null,
          at: p.at ?? u.at, step: u.dur < 0.45 ? 0 : Math.min(0.014, u.dur * 0.016),
          inMode: u.dur < 0.35 ? 'cut' : (p.inMode || 'slam'),
          inDur: u.dur < 0.45 ? 0.06 : Math.min(p.inDur || 0.13, u.dur * 0.26),
          fromScale: p.fromScale || 1.35, holdMode: p.holdMode || 'breathe', holdAmp: 0.25,
          outline: rgba(pal.bg, 0.78), outlineW: 7, ghost: false,
        });
      }
      if (p.subText && band < 0) {
        drawTrackedSerif(g, p.subText, align === 'center' ? tx : tx + (align === 'left' ? 6 : -6), ty + (p.size ? p.size * 0.62 : 95), p.subSize || 44, pal, { spacing: 18, weight: 400 });
      }
      if (p.kicker) {
        drawKicker(g, p.kicker, align === 'center' ? tx : tx + (align === 'left' ? 6 : -6), ty - (p.size ? p.size * 0.7 : 115), pal, { align, color: col(pal, 'meHi'), size: 21, spacing: 5 });
      }
      if (p.microBar !== false) drawMicroSpectrumBar(g, 760, 46, 400, 3, 0.75);
      karaokeBand(ctx, env, t, band, { y: 952 });
    });
  },

  // 2. Optical lens / plate / triptych collage on clean matte background
  optic_mask: (ctx, env, t, f, u, p) => {
    const g = ctx.g, pal = ctx.pal;
    const shape = p.shape || 'circle';
    bgLinear(g, col(pal, 'bg'), col(pal, 'bg2'), 0, 0, 1920, 1080);

    ctx.screenSpace(() => {
      if (shape === 'circle') {
        const opticCanvas = env.optics.render(p.opticMode ?? 0, t, { pal, seed: p.seed ?? 1, variant: p.variant ?? 0, k: u.k, f });
        const cx = p.cx ?? (p.textSide === 'right' ? 640 : p.textSide === 'left' ? 1280 : 960);
        const cy = p.cy ?? 505;
        const r = p.r || 385;
        for (let k = 1; k <= 3; k++) {
          g.beginPath(); g.arc(cx, cy, r + k * 28 + Math.sin(t * 1.4 + k) * 4, 0, TAU);
          g.strokeStyle = rgba(pal.me, 0.22 - k * 0.05); g.lineWidth = k === 1 ? 2 : 1.2; g.stroke();
        }
        g.save(); g.translate(cx, cy); g.rotate(t * 0.08);
        for (let i = 0; i < 72; i++) {
          const a = (i / 72) * TAU, len = i % 6 === 0 ? 16 : 7;
          g.beginPath(); g.moveTo(Math.cos(a) * (r + 8), Math.sin(a) * (r + 8)); g.lineTo(Math.cos(a) * (r + 8 + len), Math.sin(a) * (r + 8 + len));
          g.strokeStyle = rgba(pal.sub, 0.45); g.lineWidth = 1.5; g.stroke();
        }
        g.restore();
        g.save();
        g.beginPath(); g.arc(cx, cy, r, 0, TAU); g.clip();
        const s = (2 * r) / 1080 * 1.02;
        g.drawImage(opticCanvas, cx - opticCanvas.width * s / 2, cy - opticCanvas.height * s / 2, opticCanvas.width * s, opticCanvas.height * s);
        g.restore();
        g.beginPath(); g.arc(cx, cy, r, 0, TAU); g.strokeStyle = col(pal, 'meHi', 0.85); g.lineWidth = 3; g.stroke();

        const str = bgaText(env, p);
        if (p.textSide === 'right' || p.textSide === 'left') {
          const tx = p.textSide === 'right' ? 1450 : 470;
          if (str) drawKinetic(g, str, t, {
            x: tx, y: 490, size: p.size || 118, maxW: 620, role: 'serif', weight: 400, spacingEm: 0.05,
            color: col(pal, 'text'), at: p.at ?? u.at, step: u.dur < 0.45 ? 0 : 0.012, inMode: u.dur < 0.35 ? 'cut' : 'slam', inDur: 0.12, fromScale: 1.3, holdMode: 'breathe', holdAmp: 0.2,
          });
          if (p.subText && (p.bandLine ?? -1) < 0) drawTrackedSerif(g, p.subText, tx, 625, 44, pal, { spacing: 16 });
          drawKicker(g, p.kicker || 'OPTICAL LENS', tx, 345, pal, { align: 'center', color: col(pal, 'me') });
        } else if (str) {
          drawKinetic(g, str, t, {
            x: 960, y: 62, size: p.size || 50, maxW: 1500, role: 'serif', weight: 400, spacingEm: 0.12,
            color: col(pal, 'text'), at: p.at ?? u.at, step: u.dur < 0.45 ? 0 : 0.012, inMode: u.dur < 0.35 ? 'cut' : 'slam', inDur: 0.12, holdMode: 'still',
          });
        }
      } else if (shape === 'square') {
        const opticCanvas = env.optics.render(p.opticMode ?? 0, t, { pal, seed: p.seed ?? 1, variant: p.variant ?? 0, k: u.k, f });
        const w = p.plateW || 1080, h = p.plateH || 700;
        const cx = p.textSide === 'right' ? 660 : p.textSide === 'left' ? 1260 : 960, cy = p.cy ?? 505;
        const rot = p.plateRot ?? -0.018;
        g.save(); g.translate(cx, cy); g.rotate(rot);
        g.fillStyle = rgba(pal.me, 0.9); g.fillRect(-w / 2 + 18, -h / 2 + 18, w, h);
        g.fillStyle = rgba(pal.you, 0.55); g.fillRect(-w / 2 - 12, -h / 2 - 12, w, h);
        g.save(); g.beginPath(); g.rect(-w / 2, -h / 2, w, h); g.clip();
        const s = Math.max(w / opticCanvas.width, h / opticCanvas.height) * 1.06;
        const dw = opticCanvas.width * s, dh = opticCanvas.height * s;
        const slide = Math.sin(u.k * Math.PI) * 18;
        g.drawImage(opticCanvas, -dw / 2 + slide, -dh / 2, dw, dh);
        g.restore();
        g.strokeStyle = col(pal, 'meHi', 0.85); g.lineWidth = 2.5; g.strokeRect(-w / 2, -h / 2, w, h);
        g.restore();

        if (p.textSide === 'right' || p.textSide === 'left') {
          const tx = p.textSide === 'right' ? 1450 : 470;
          const str = bgaText(env, p);
          if (str) drawKinetic(g, str, t, {
            x: tx, y: 490, size: p.size || 108, maxW: 580, role: 'serif', weight: 400,
            color: col(pal, 'text'), at: p.at ?? u.at, step: u.dur < 0.45 ? 0 : 0.012, inMode: u.dur < 0.35 ? 'cut' : 'slam', inDur: 0.12, holdMode: 'breathe', holdAmp: 0.2,
          });
          if (p.subText && (p.bandLine ?? -1) < 0) drawTrackedSerif(g, p.subText, tx, 615, 42, pal, { spacing: 14 });
        }
      } else {
        // triptych or diptych — render per column so each panel is genuinely distinct
        const n = shape === 'diptych' ? 2 : (p.panels || 3);
        const gap = 18, totalW = 1700, pw = (totalW - gap * (n - 1)) / n, x0 = (1920 - totalW) / 2;
        const py = 136, ph = 762;
        const labels = p.labels || ['CH-1', 'CH-2', 'CH-3'];
        for (let i = 0; i < n; i++) {
          const px = x0 + i * (pw + gap);
          const slide = (1 - outExpo(clamp(u.since / 0.22 - i * 0.03))) * (i % 2 ? -1 : 1) * 70;
          const cOpt = env.optics.render(p.opticMode ?? 0, t + i * 0.37, { pal, seed: (p.seed ?? 1) + i * 131, variant: (i + (p.variant ?? 0)) % 3, k: u.k, f });
          g.save(); g.translate(0, slide);
          g.fillStyle = rgba(pal.panel || pal.bg2, 1); g.fillRect(px - 3, py - 3, pw + 6, ph + 6);
          g.save(); g.beginPath(); g.rect(px, py, pw, ph); g.clip();
          const s = ph / cOpt.height;
          const dw = cOpt.width * s;
          g.drawImage(cOpt, px + pw / 2 - dw / 2, py, dw, ph);
          g.fillStyle = rgba(pal.bg, 0.05 + 0.05 * i); g.fillRect(px, py, pw, ph);
          const lg = g.createLinearGradient(0, py + ph - 120, 0, py + ph);
          lg.addColorStop(0, rgba(pal.bg, 0)); lg.addColorStop(1, rgba(pal.bg, 0.4));
          g.fillStyle = lg; g.fillRect(px, py + ph - 120, pw, 120);
          g.restore();
          g.strokeStyle = rgba(pal.me, 0.65); g.lineWidth = 2; g.strokeRect(px, py, pw, ph);
          g.fillStyle = rgba(pal.bg, 0.78); g.fillRect(px + 10, py + 12, 92, 28);
          drawKicker(g, labels[i % labels.length], px + 20, py + 27, pal, { size: 18, color: col(pal, 'meHi') });
          g.restore();
        }
        const str = bgaText(env, p);
        if (str) drawKinetic(g, str, t, {
          x: 960, y: 62, size: p.size || 50, maxW: 1500, role: 'serif', weight: 400, spacingEm: 0.1,
          color: col(pal, 'text'), at: p.at ?? u.at, step: u.dur < 0.45 ? 0 : 0.012, inMode: u.dur < 0.35 ? 'cut' : 'slam', inDur: 0.12, holdMode: 'still',
        });
      }
      karaokeBand(ctx, env, t, p.bandLine ?? -1, { y: 952 });
    });
  },

  // 3. Scientific optical plate diagrams (crisp vector geometry)
  optic_plate: (ctx, env, t, f, u, p) => {
    const g = ctx.g, pal = ctx.pal;
    const kind = p.diagram || 'prism';
    g.fillStyle = col(pal, 'bg'); g.fillRect(-300, -300, 2600, 1700);
    g.strokeStyle = rgba(pal.me, 0.05); g.lineWidth = 1;
    for (let x = 60; x < 1900; x += 60) { g.beginPath(); g.moveTo(x, 60); g.lineTo(x, 1020); g.stroke(); }
    for (let y = 60; y < 1040; y += 60) { g.beginPath(); g.moveTo(60, y); g.lineTo(1860, y); g.stroke(); }
    g.strokeStyle = rgba(pal.sub, 0.45); g.lineWidth = 2; g.strokeRect(54, 54, 1812, 972);

    ctx.screenSpace(() => {
      drawKicker(g, `PLATE ${p.plateNo || 'IV'} · REV ${p.rev || 3}`, 90, 92, pal, { color: col(pal, 'me'), size: 22 });
      drawKicker(g, `λ 380 – 780 nm`, 1830, 92, pal, { align: 'right', color: col(pal, 'sub'), size: 20 });
      const brightBg = (pal.bg[0] + pal.bg[1] + pal.bg[2]) / 3 > 120;
      const inkCol = brightBg ? '#141828' : col(pal, 'text');
      const faintCol = rgba(pal.sub, brightBg ? 0.7 : 0.55);

      if (kind === 'prism') {
        const cx = 620, cy = 535, R = 225, ang = -0.1 + Math.sin(t * 0.7) * 0.05;
        const v = [
          [cx + Math.cos(ang - Math.PI / 2) * R, cy + Math.sin(ang - Math.PI / 2) * R],
          [cx + Math.cos(ang - Math.PI / 2 + TAU / 3) * R, cy + Math.sin(ang - Math.PI / 2 + TAU / 3) * R],
          [cx + Math.cos(ang - Math.PI / 2 - TAU / 3) * R, cy + Math.sin(ang - Math.PI / 2 - TAU / 3) * R],
        ];
        g.strokeStyle = inkCol; g.lineWidth = 3;
        g.beginPath(); g.moveTo(v[0][0], v[0][1]); g.lineTo(v[1][0], v[1][1]); g.lineTo(v[2][0], v[2][1]); g.closePath(); g.stroke();
        g.fillStyle = rgba(pal.me, brightBg ? 0.12 : 0.08); g.fill();
        const e1a = v[1], e1b = v[0];
        const hx = e1a[0] + (e1b[0] - e1a[0]) * 0.56, hy = e1a[1] + (e1b[1] - e1a[1]) * 0.56;
        g.strokeStyle = inkCol; g.lineWidth = 3.5;
        g.beginPath(); g.moveTo(120, hy + 46); g.lineTo(hx, hy); g.stroke();
        g.save(); g.setLineDash([6, 8]); g.strokeStyle = faintCol; g.lineWidth = 1.5;
        g.beginPath(); g.moveTo(hx - 90, hy - 26); g.lineTo(hx + 90, hy + 26); g.stroke(); g.restore();

        const cols = ['#8B5CFF', '#4B6BFF', '#2BB8FF', '#26E0C8', '#7EEA4E', '#FFE042', '#FF8B2C', '#FF3B52'];
        const wls = ['405', '436', '470', '505', '546', '589', '633', '700'];
        for (let i = 0; i < cols.length; i++) {
          const k = (i - 3.5) / 3.5;
          const ex = 1040, ey = hy - 50 + i * 30 + k * 6;
          const mx = (hx + ex) * 0.52, my = hy - 30 + i * 14;
          g.strokeStyle = cols[i]; g.lineWidth = 3.2;
          g.beginPath(); g.moveTo(hx, hy); g.lineTo(mx, my); g.lineTo(1070, ey); g.stroke();
          setFont(g, 17, 'mono', 700); g.textAlign = 'left'; g.textBaseline = 'middle';
          g.fillStyle = cols[i]; g.fillText(wls[i] + ' nm', 1082, ey);
        }
        drawKicker(g, 'Fig. 3.2  REFRACTION OF WHITE LIGHT', 120, 895, pal, { size: 19, color: col(pal, 'sub') });
      } else if (kind === 'wave') {
        const x0 = 140, x1 = 1180, midY1 = 360, midY2 = 590, sumY = 820;
        g.strokeStyle = rgba(pal.sub, 0.2); g.lineWidth = 1.2;
        for (const my of [midY1, midY2, sumY]) { g.beginPath(); g.moveTo(x0, my); g.lineTo(x1, my); g.stroke(); }
        for (let gx = x0; gx <= x1; gx += 40) { g.beginPath(); g.moveTo(gx, 250); g.lineTo(gx, 890); g.stroke(); }
        const ph = t * 3.2;
        g.lineWidth = 3.5;
        g.strokeStyle = col(pal, 'me'); g.beginPath();
        for (let x = x0; x <= x1; x += 4) { const u0 = (x - x0) / 90; const y = midY1 - Math.sin(u0 - ph) * 64 * (0.7 + 0.3 * f.mid); x === x0 ? g.moveTo(x, y) : g.lineTo(x, y); }
        g.stroke();
        g.strokeStyle = col(pal, 'you'); g.beginPath();
        for (let x = x0; x <= x1; x += 4) { const u0 = (x - x0) / 90; const y = midY2 - Math.sin(u0 * 2 - ph * 1.4 + 1.1) * 44; x === x0 ? g.moveTo(x, y) : g.lineTo(x, y); }
        g.stroke();
        g.strokeStyle = inkCol; g.lineWidth = 4; g.beginPath();
        for (let x = x0; x <= x1; x += 4) {
          const u0 = (x - x0) / 90;
          const y = sumY - (Math.sin(u0 - ph) * 52 + Math.sin(u0 * 2 - ph * 1.4 + 1.1) * 34);
          x === x0 ? g.moveTo(x, y) : g.lineTo(x, y);
        }
        g.stroke();
        drawKicker(g, 'SPECTRUM', 1300, 260, pal, { color: col(pal, 'sub'), size: 20 });
        for (let i = 0; i < 14; i++) {
          const bh = (0.25 + 0.7 * Math.abs(Math.sin(i * 1.3 + t * 2))) * (420 / (1 + (i % 5) * 0.4)) * (0.6 + 0.5 * f.mid);
          g.fillStyle = i % 3 === 0 ? col(pal, 'meHi') : rgba(pal.me, 0.75);
          g.fillRect(1305 + i * 34, 720 - bh, 20, bh);
        }
        
      } else if (kind === 'slit') {
        const wallX = 420, slitY = [470, 610];
        g.strokeStyle = inkCol; g.lineWidth = 10;
        g.beginPath(); g.moveTo(wallX, 180); g.lineTo(wallX, slitY[0] - 22); g.moveTo(wallX, slitY[0] + 22); g.lineTo(wallX, slitY[1] - 22); g.moveTo(wallX, slitY[1] + 22); g.lineTo(wallX, 880); g.stroke();
        for (let r = 40; r < 760; r += 46) {
          const rr = r + (t * 180) % 46;
          for (const sy of slitY) {
            g.beginPath(); g.arc(wallX, sy, rr, -Math.PI / 2.3, Math.PI / 2.3);
            g.strokeStyle = rgba(pal.me, clamp(1 - rr / 800, 0.06, 0.6)); g.lineWidth = 2.4; g.stroke();
          }
        }
        const sx = 1100;
        g.strokeStyle = rgba(pal.sub, 0.4); g.lineWidth = 2; g.beginPath(); g.moveTo(sx, 180); g.lineTo(sx, 880); g.stroke();
        g.strokeStyle = col(pal, 'meHi'); g.lineWidth = 3.5; g.beginPath();
        for (let y = 180; y <= 880; y += 3) {
          const d = (y - 540) / 120;
          const val = Math.abs(d) < 1e-4 ? 1 : Math.pow(Math.sin(Math.PI * d) / (Math.PI * d), 2);
          const xx = sx - val * 200;
          y === 180 ? g.moveTo(xx, y) : g.lineTo(xx, y);
        }
        g.stroke();
        drawKicker(g, 'I(θ) ∝ sinc²', 960, 910, pal, { size: 20, color: col(pal, 'sub') });
      } else {
        const cx = 650, cy = 540, R = 265;
        g.strokeStyle = rgba(pal.me, 0.65); g.lineWidth = 2;
        g.beginPath(); g.arc(cx, cy, R, 0, TAU); g.stroke();
        for (let lat = -60; lat <= 60; lat += 30) {
          const y = cy - R * Math.sin(lat * Math.PI / 180), rr = R * Math.cos(lat * Math.PI / 180);
          g.beginPath(); g.ellipse(cx, y, rr, rr * 0.16, 0, 0, TAU); g.strokeStyle = rgba(pal.sub, 0.35); g.lineWidth = 1.5; g.stroke();
        }
        for (let lon = 0; lon < 180; lon += 30) {
          g.beginPath(); g.ellipse(cx, cy, R * Math.abs(Math.cos((lon + t * 12) * Math.PI / 180)), R, 0, 0, TAU); g.strokeStyle = rgba(pal.me, 0.28); g.lineWidth = 1.4; g.stroke();
        }
        g.strokeStyle = inkCol; g.lineWidth = 2;
        g.beginPath(); g.moveTo(cx - R - 40, cy); g.lineTo(cx + R + 40, cy); g.moveTo(cx, cy - R - 40); g.lineTo(cx, cy + R + 40); g.stroke();
        const va = t * 1.1, vx = cx + Math.cos(va) * R * 0.8, vy = cy - Math.sin(t * 0.7) * R * 0.65;
        g.strokeStyle = col(pal, 'you'); g.lineWidth = 5;
        g.beginPath(); g.moveTo(cx, cy); g.lineTo(vx, vy); g.stroke();
        g.fillStyle = col(pal, 'you'); g.beginPath(); g.arc(vx, vy, 12, 0, TAU); g.fill();
        setFont(g, 24, 'serif', 400); g.fillStyle = inkCol; g.textAlign = 'left'; g.fillText('S₁', cx + R + 50, cy); g.fillText('S₃', cx, cy - R - 50);
        drawKicker(g, 'POINCARÉ SPHERE', 1200, 270, pal, { color: col(pal, 'sub'), size: 20 });
      }

      const titleX = kind === 'wave' ? 1300 : 1215, titleY = kind === 'wave' ? 835 : (kind === 'prism' ? 560 : 450);
      const str = bgaText(env, p);
      if (str) {
        drawKinetic(g, str, t, {
          x: titleX + (kind === 'wave' ? 235 : 225), y: titleY, size: kind === 'wave' ? 46 : 60, maxW: 410, align: 'center', role: 'serif', weight: 400, spacingEm: 0.02,
          color: inkCol, at: p.at ?? u.at, step: 0.01, inMode: u.dur < 0.35 ? 'cut' : 'slam', inDur: 0.12, holdMode: 'still',
          outline: rgba(pal.bg, 0.6), outlineW: 4,
        });
      }
      if (kind !== 'wave') {
        if (p.subText) drawTrackedSerif(g, p.subText, titleX + 4, titleY + 88, 48, pal, { align: 'left', spacing: 22, color: inkCol, weight: 400 });
        if (p.formula) {
          setFont(g, 24, 'serif', 400, 1); g.textAlign = 'left'; g.textBaseline = 'middle';
          g.fillStyle = col(pal, 'me'); g.fillText(p.formula, titleX, titleY + 162);
        }
        drawKicker(g, p.paramText || `λ = 589.29 nm   n = 1.517`, titleX, titleY + 218, pal, { size: 19, color: col(pal, 'sub') });
      }
      karaokeBand(ctx, env, t, p.bandLine ?? -1, { y: 985 });
    });
  },

  // 4. Chapter card: Roman numeral + optical theme word + Chinese term
  chapter_card: (ctx, env, t, f, u, p) => {
    const gc = ctx.g, pal = ctx.pal;
    const canvas = env.optics.render(p.opticMode ?? 0, t, { pal, seed: p.seed ?? 1, variant: p.variant ?? 0, k: u.k, f });
    gc.drawImage(canvas, -20, -11, 1960, 1102);
    ctx.screenSpace(() => {
      gc.fillStyle = rgba(pal.bg, 0.68); gc.fillRect(0, 0, 1920, 1080);
      const kIn = outExpo(clamp(u.since / 0.24));
      gc.save(); gc.globalAlpha = kIn;
      gc.fillStyle = rgba(pal.sub, 0.55); gc.fillRect(220, 285, 1480 * kIn, 2); gc.fillRect(220, 805, 1480, 2);
      drawMicroSpectrumBar(gc, 220, 285, 220 * kIn, 3, 1);
      drawTrackedSerif(gc, p.roman || 'I', 355, 545, 230, pal, { spacing: 6, weight: 400, color: col(pal, 'meHi') });
      const str = bgaText(env, p);
      if (str) {
        drawKinetic(gc, str, t, {
          x: 1030, y: 505, size: p.size || 126, maxW: 1120, role: 'serif', weight: 400, spacingEm: 0.06,
          color: col(pal, 'text'), at: u.at, step: 0.01, inMode: u.dur < 0.5 ? 'cut' : 'slam', inDur: 0.12, fromScale: 1.2, holdMode: 'still',
        });
      }
      if (p.subText) drawTrackedSerif(gc, p.subText, 1030, 635, 52, pal, { spacing: 26, color: col(pal, 'sub'), weight: 400 });
      drawKicker(gc, p.kicker || `OPTICAL SECTION ${p.roman || 'I'}   ·   DREAM AWAY`, 960, 865, pal, { align: 'center', color: col(pal, 'me'), size: 20 });
      gc.restore();
    });
  },
};
