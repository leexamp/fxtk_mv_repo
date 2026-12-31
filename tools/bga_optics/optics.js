// optics.js — WebGL2 physical-inspired optical material layer for BGA MVs.
// Modes: 0 PRISM (Snell dispersion), 1 THIN_FILM (soap bubble interference),
// 2 SPECTRAL_FAN (continuous dispersion wedge), 3 BIREFRINGENCE (vivid polarized interference),
// 4 CAUSTICS (Voronoi chromatic liquid caustics), 5 DICHROIC (3D coated glass plates).

const VS = `#version 300 es
out vec2 vUv;
void main() {
  vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
  vUv = p;
  gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}`;

const FS = `#version 300 es
precision highp float;
in vec2 vUv;
out vec4 outColor;

uniform vec2 uRes;
uniform float uT, uSeed, uVariant, uK;
uniform int uMode;
uniform float uLow, uMid, uHigh;
uniform vec3 uBg, uBg2, uMe, uMeHi, uYou;
uniform vec2 uQPos[56];
uniform vec4 uQInfo[14];

#define PI 3.14159265359
#define TAU 6.28318530718

float hash11(float p) { p = fract(p * 0.1031); p += dot(p, p + 33.33); p = fract(p * (p + p)); return fract(p); }
float hash21(vec2 p) { vec3 p3 = fract(vec3(p.xyx) * 0.1031); p3 += dot(p3, p3.yzx + 33.33); return fract((p3.x + p3.y) * p3.z); }
vec2 hash22(vec2 p) { return vec2(hash21(p), hash21(p + vec2(17.31, 91.7))); }
float noise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(hash21(i), hash21(i + vec2(1, 0)), f.x), mix(hash21(i + vec2(0, 1)), hash21(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) {
  float v = 0.0, a = 0.5;
  mat2 r = mat2(0.8, -0.6, 0.6, 0.8);
  for (int i = 0; i < 4; i++) { v += a * noise(p); p = r * p * 2.03 + 13.1; a *= 0.5; }
  return v;
}

vec3 wlRGB(float wl) {
  float r = exp(-pow((wl - 615.0) / 40.0, 2.0)) + 0.48 * exp(-pow((wl - 420.0) / 22.0, 2.0));
  float g = exp(-pow((wl - 545.0) / 36.0, 2.0));
  float b = exp(-pow((wl - 460.0) / 31.0, 2.0));
  return vec3(r, g, b);
}

// 3-wavelength thin-film interference -> vivid saturated pearlescent color (cyan/pink/gold/mint order)
vec3 filmColor(float cosTheta, float thickNm, float nFilm) {
  float sin2 = max(0.0, 1.0 - (1.0 - cosTheta * cosTheta) / (nFilm * nFilm));
  float ct2 = sqrt(sin2);
  float opd = 2.0 * nFilm * thickNm * ct2;
  vec3 ph = TAU * opd / vec3(665.0, 530.0, 445.0) + PI;
  vec3 c = 0.5 - 0.5 * cos(ph);
  // pearl softening: lift minima slightly so film never goes muddy black
  return pow(clamp(c * 0.86 + 0.14, 0.0, 1.0), vec3(1.05));
}

float segDist(vec2 p, vec2 a, vec2 b) {
  vec2 pa = p - a, ba = b - a;
  float h = clamp(dot(pa, ba) / max(dot(ba, ba), 1e-6), 0.0, 1.0);
  return length(pa - ba * h);
}
vec2 rot2(vec2 p, float a) { float c = cos(a), s = sin(a); return vec2(p.x * c - p.y * s, p.x * s + p.y * c); }

float raySeg(vec2 o, vec2 d, vec2 a, vec2 b) {
  vec2 e = b - a;
  float den = d.x * e.y - d.y * e.x;
  if (abs(den) < 1e-7) return -1.0;
  vec2 diff = a - o;
  float t = (diff.x * e.y - diff.y * e.x) / den;
  float u = (diff.x * d.y - diff.y * d.x) / den;
  if (t > 0.0004 && u >= 0.0 && u <= 1.0) return t;
  return -1.0;
}

void bgBase(out vec3 c, vec2 uv) {
  float g = fbm(uv * 3.0 + vec2(uT * 0.04, uSeed));
  c = mix(uBg, uBg2, smoothstep(0.15, 0.9, g) * 0.75);
  float vig = 1.0 - 0.5 * length((uv - 0.5) * vec2(1.2, 1.0));
  c *= clamp(vig, 0.35, 1.0);
}

float quadInsideSD(vec2 p, int q) {
  int base = q * 4;
  vec2 a = uQPos[base], b = uQPos[base + 1], c = uQPos[base + 2], d = uQPos[base + 3];
  vec2 e0 = b - a, e1 = c - b, e2 = d - c, e3 = a - d;
  vec2 n0 = vec2(e0.y, -e0.x), n1 = vec2(e1.y, -e1.x), n2 = vec2(e2.y, -e2.x), n3 = vec2(e3.y, -e3.x);
  vec2 ctr = (a + b + c + d) * 0.25;
  if (dot(ctr - a, n0) > 0.0) n0 = -n0;
  if (dot(ctr - b, n1) > 0.0) n1 = -n1;
  if (dot(ctr - c, n2) > 0.0) n2 = -n2;
  if (dot(ctr - d, n3) > 0.0) n3 = -n3;
  float s0 = dot(p - a, normalize(n0)), s1 = dot(p - b, normalize(n1)), s2 = dot(p - c, normalize(n2)), s3 = dot(p - d, normalize(n3));
  // all s_i <= 0 when inside (since n are outward). Signed distance approx = max(s_i)
  return -max(max(s0, s1), max(s2, s3));
}

vec3 voronoiCaustic(vec2 x, float t) {
  vec2 n = floor(x), f = fract(x);
  float f1 = 8.0, f2 = 8.0;
  for (int j = -1; j <= 1; j++) {
    for (int i = -1; i <= 1; i++) {
      vec2 g = vec2(float(i), float(j));
      vec2 o = hash22(n + g);
      vec2 r = g + 0.5 + 0.38 * sin(t * 0.9 + TAU * o) - f;
      float d = dot(r, r);
      if (d < f1) { f2 = f1; f1 = d; } else if (d < f2) { f2 = d; }
    }
  }
  return vec3(sqrt(f1), sqrt(f2), 0.0);
}

void main() {
  vec2 uv = vUv;
  float aspect = uRes.x / uRes.y;
  vec2 p = (uv - 0.5) * vec2(aspect, 1.0);
  float t = uT;
  float sd = fract(uSeed * 0.6180339 + uVariant * 0.171) * 10.0; // bounded seed phase
  vec3 col;
  bgBase(col, uv);

  if (uMode == 0) {
    // PRISM: equilateral prism upright with bounded tilt; exaggerated Snell dispersion into clear rainbow fan
    float ang = (sd - 5.0) * 0.035 + sin(t * 0.6 + sd) * 0.07;
    vec2 c0 = vec2(-0.08 + (sd - 5.0) * 0.012, -0.01);
    float R = 0.36;
    vec2 vA = rot2(vec2(0.0, R), ang) + c0;
    vec2 vB = rot2(vec2(-R * 0.866, -R * 0.5), ang) + c0;
    vec2 vC = rot2(vec2(R * 0.866, -R * 0.5), ang) + c0;
    vec2 tri[3]; tri[0] = vA; tri[1] = vC; tri[2] = vB; // CCW in y-up
    vec2 ctr = (vA + vB + vC) / 3.0;

    vec2 beamO = vec2(-aspect * 0.68, c0.y + 0.06);
    vec2 beamD = normalize(vec2(1.0, 0.02));

    float beamHitT = 1e9; vec2 hitN = vec2(0.0); bool hit = false;
    for (int e = 0; e < 3; e++) {
      vec2 a = tri[e], b = tri[(e + 1) % 3];
      float th = raySeg(beamO, beamD, a, b);
      if (th > 0.0 && th < beamHitT) {
        vec2 n = normalize(vec2(b.y - a.y, -(b.x - a.x)));
        if (dot(ctr - a, n) > 0.0) n = -n;
        beamHitT = th; hitN = n; hit = true;
      }
    }
    vec3 raysAcc = vec3(0.0);
    if (hit) {
      vec2 entryP = beamO + beamD * beamHitT;
      for (int k = 0; k < 24; k++) {
        float wl = 405.0 + float(k) * (695.0 - 405.0) / 23.0;
        float fk = float(k) / 23.0;
        // exaggerated artistic dispersion for visible spectrum separation
        float ior = mix(1.66, 1.37, fk);
        vec3 ri3 = refract(vec3(beamD, 0.0), vec3(hitN, 0.0), 1.0 / ior);
        vec2 dIn = length(ri3.xy) > 0.01 ? normalize(ri3.xy) : rot2(beamD, -0.4);
        float tIn = 1e9; vec2 nOut = vec2(0.0); bool found = false;
        for (int e = 0; e < 3; e++) {
          vec2 a = tri[e], b = tri[(e + 1) % 3];
          float th = raySeg(entryP + dIn * 0.002, dIn, a, b);
          if (th > 0.0 && th < tIn) {
            vec2 n = normalize(vec2(b.y - a.y, -(b.x - a.x)));
            if (dot(ctr - a, n) > 0.0) n = -n;
            tIn = th; nOut = n; found = true;
          }
        }
        if (found) {
          vec2 exitP = entryP + dIn * tIn;
          // single-point artistic spectrum fan anchored at right-exit area for clear, wide rainbow separation
          vec2 exitC = c0 + rot2(vec2(R * 0.42, -0.02), ang);
          float fanAngle = -0.10 + (0.5 - fk) * 1.05 + sin(t * 0.45 + sd) * 0.08;
          vec2 dFan = vec2(cos(fanAngle), sin(fanAngle));
          vec3 wc = wlRGB(wl);
          float d1 = segDist(p, entryP, exitC);
          float d2 = segDist(p, exitC, exitC + dFan * 3.5);
          raysAcc += wc * (exp(-d1 / 0.006) * 0.22 + exp(-d2 / 0.0085) * 1.05 + exp(-d2 / 0.032) * 0.065);
        }
      }
    }
    vec2 beamEnd = hit ? (beamO + beamD * beamHitT) : (beamO + beamD * 2.5);
    float dB = segDist(p, beamO, beamEnd);
    col += vec3(1.0, 0.98, 0.94) * (exp(-dB / 0.004) * 1.15 + exp(-dB / 0.035) * 0.10);

    float dEdge = 1e9; bool inside = true;
    for (int e = 0; e < 3; e++) {
      vec2 a = tri[e], b = tri[(e + 1) % 3];
      dEdge = min(dEdge, segDist(p, a, b));
      vec2 n = normalize(vec2(b.y - a.y, -(b.x - a.x)));
      if (dot(ctr - a, n) > 0.0) n = -n;
      if (dot(p - a, n) > 0.0) inside = false;
    }
    if (inside) {
      col = mix(col, uBg2 * 0.65 + uMe * 0.03, 0.7);
      col += raysAcc * 1.15 + uMeHi * exp(-dEdge / 0.02) * 0.22;
    } else {
      col += raysAcc;
    }
    col += uMeHi * exp(-dEdge / 0.0035) * 0.85 + uMe * exp(-dEdge / 0.018) * 0.18;
  } else if (uMode == 1) {
    // THIN_FILM luminous pearlescent soap bubbles
    float bgGlowB = exp(-length(p - vec2(0.0, 0.02)) * 2.2);
    col = mix(uBg, uBg2 * 1.35, bgGlowB) + uMe * 0.06 * bgGlowB;
    for (int i = 8; i >= 0; i--) {
      float fi = float(i);
      float rr = i == 0 ? 0.37 : (0.12 + 0.06 * hash11(fi * 7.1 + floor(sd)));
      vec2 center;
      if (i == 0) center = vec2(0.0, 0.015) + vec2(sin(t * 0.55 + sd) * 0.025, cos(t * 0.5 + sd) * 0.025);
      else {
        float a = fi * 2.39996 + t * (0.13 + 0.04 * hash11(fi + sd)) + sd;
        float rad = 0.46 + 0.22 * hash11(fi * 3.3 + floor(sd));
        center = vec2(cos(a) * rad * 1.45, sin(a) * rad * 0.95);
      }
      vec2 q = (p - center) / rr;
      float r = length(q);
      col += uMe * exp(-abs(r - 1.0) * 28.0) * 0.06;
      if (r < 1.0) {
        float nz = sqrt(max(0.0, 1.0 - r * r));
        float filmTh = 300.0 + 190.0 * sin(q.x * 2.4 + t * 0.9 + fi) + 140.0 * cos(q.y * 3.2 - t * 0.7) + 120.0 * noise(q * 3.0 + t * 0.2);
        vec3 fc = filmColor(nz, filmTh, 1.33);
        float fres = pow(1.0 - nz, 1.8);
        // pearlescent interior: translucent tinted core + vivid film sheen
        vec3 innerBase = mix(uBg2, uMe * 0.5 + uYou * 0.25, 0.4 + 0.3 * q.y);
        vec3 body = mix(innerBase, fc * 1.28, 0.42 + 0.48 * fres) + fc * 0.18;
        // softbox window reflections
        float hl1 = smoothstep(0.24, 0.19, length((q - vec2(-0.34, 0.38)) * vec2(1.15, 1.7)));
        float hl2 = smoothstep(0.11, 0.08, length(q - vec2(-0.5, 0.16)));
        float rim = smoothstep(0.90, 0.985, r);
        body = mix(body, filmColor(0.95, filmTh + 120.0, 1.33) * 1.25, rim * 0.65);
        body += vec3(1.0, 0.99, 0.97) * (hl1 * 0.88 + hl2 * 0.6) + vec3(1.0) * smoothstep(0.965, 0.995, r) * 0.85;
        col = mix(col, body, smoothstep(1.0, 0.975, r) * 0.96);
      }
    }
  } else if (uMode == 2) {
    // SPECTRAL_FAN: continuous spectral wedge + aperture glow (no discrete thin lines)
    vec2 apex = uVariant < 0.5 ? vec2(-0.46 * aspect * 0.8, -0.04) : (uVariant < 1.5 ? vec2(0.0, 0.26) : vec2(0.46 * aspect * 0.8, 0.04));
    float aim = uVariant < 0.5 ? 0.10 : (uVariant < 1.5 ? -1.57 : 2.85);
    float baseA = aim + 0.22 * sin(t * 0.65 + sd);
    float spread = 0.34 + 0.08 * sin(t * 0.9 + sd) + 0.06 * uLow;
    vec2 rel = p - apex;
    float dist = length(rel);
    float pa = atan(rel.y, rel.x);
    // wrap angle difference to [-pi, pi]
    float da = pa - baseA;
    da = atan(sin(da), cos(da));
    float fpos = (da + spread) / (2.0 * spread);
    float inFan = smoothstep(0.0, 0.015, fpos) * smoothstep(1.0, 0.985, fpos) * smoothstep(0.02, 0.14, dist);
    float wl = mix(405.0, 695.0, clamp(fpos, 0.0, 1.0));
    vec3 fanCol = wlRGB(wl);
    // gentle internal ray striation (subtle light modulation, still continuous spectrum)
    float striate = 0.82 + 0.18 * cos(fpos * TAU * 24.0);
    float falloff = exp(-dist * 1.15) * (0.85 + 0.35 * uMid);
    col += fanCol * inFan * falloff * striate * 1.35 + fanCol * exp(-abs(da) / spread * 4.0) * exp(-dist * 1.8) * 0.12 * step(abs(da), spread * 2.0);
    float core = length(p - apex);
    col += vec3(1.0, 0.98, 0.95) * (exp(-core / 0.018) * 1.5 + exp(-core / 0.09) * 0.28);
    // diffraction floor grid receding in lower part of frame
    if (p.y < -0.28) {
      float persp = 1.0 / (-p.y - 0.2);
      float gy = abs(fract(persp * 0.8 + t * 1.6) - 0.5);
      float gx = abs(fract(p.x * persp * 0.7) - 0.5);
      float grid = (smoothstep(0.06, 0.0, gy) + smoothstep(0.06, 0.0, gx)) * smoothstep(-0.28, -0.45, p.y);
      col += uMe * grid * 0.12;
    }
  } else if (uMode == 3) {
    // BIREFRINGENCE: vivid jewel-tone polarized interference bands
    vec2 q = rot2(p, t * 0.06 + sd);
    float s1 = length(q - vec2(-0.3 * cos(t * 0.3 + sd), -0.15 * sin(t * 0.4)));
    float s2 = length(q - vec2(0.3 * cos(t * 0.27 + sd), 0.16 * sin(t * 0.35 + sd)));
    float freq = 24.0 + 6.0 * uLow;
    float field = (sin(s1 * freq - t * 2.0) + sin(s2 * freq - t * 1.7)) * 0.5;
    float opd = 260.0 + 340.0 * field + 150.0 * length(q);
    vec3 ph = TAU * opd / vec3(660.0, 510.0, 420.0);
    float w1 = 0.5 + 0.5 * cos(ph.r), w2 = 0.5 + 0.5 * cos(ph.g), w3 = 0.5 + 0.5 * cos(ph.b);
    vec3 ir = mix(uMe, uYou, clamp(w1 * 1.15, 0.0, 1.0)) * (0.55 + 0.65 * w2) + uMeHi * (w3 * 0.42);
    float ext = smoothstep(0.08, 0.34, abs(sin(PI * opd / 760.0)));
    col = mix(uBg * 0.85, ir * 1.12, ext);
    float contour = smoothstep(0.035, 0.0, abs(fract(opd / 110.0) - 0.5) - 0.465);
    col += uMeHi * contour * 0.10;
  } else if (uMode == 4) {
    // CAUSTICS: Voronoi F2-F1 ridge caustics with chromatic dispersion offsets
    vec2 uvC = p * 2.2 + vec2(sd, t * 0.05);
    vec3 cr = voronoiCaustic(uvC * 1.03 + vec2(0.035, 0.0), t).xyz;
    vec3 cg = voronoiCaustic(uvC, t).xyz;
    vec3 cb = voronoiCaustic(uvC * 0.97 - vec2(0.035, 0.0), t).xyz;
    float rr = pow(clamp(1.0 - (cr.y - cr.x) * 3.4, 0.0, 1.0), 4.0);
    float gg = pow(clamp(1.0 - (cg.y - cg.x) * 3.4, 0.0, 1.0), 4.0);
    float bb = pow(clamp(1.0 - (cb.y - cb.x) * 3.4, 0.0, 1.0), 4.0);
    vec3 web = vec3(rr, gg, bb);
    vec3 tint = mix(uMe, uYou, 0.5 + 0.5 * sin(p.x * 2.5 + t * 0.5));
    col = mix(uBg, uBg2 * 1.4, fbm(p * 3.0 + t * 0.1)) + web * (mix(tint, vec3(1.0), 0.35) * 1.5) + uMeHi * pow(web, vec3(3.0)) * 0.25;
  } else {
    // DICHROIC 3D coated plates
    for (int i = 0; i < 14; i++) {
      vec4 inf = uQInfo[i];
      float sdIn = quadInsideSD(p, i);
      col += filmColor(0.55, inf.x, 1.48) * exp(-abs(sdIn) * 60.0) * 0.10;
      if (sdIn > -0.003) {
        float ct = clamp(inf.y, 0.05, 1.0);
        float thick = inf.x + 90.0 * sin(p.x * 12.0 + inf.w + t * 0.6);
        vec3 fc = filmColor(ct, thick, 1.48);
        float band = exp(-pow((dot(p, vec2(cos(inf.w), sin(inf.w))) * 10.0 + sin(t * 0.8 + float(i)) * 1.4), 2.0));
        vec3 body = mix(fc * 0.85 + uBg2 * 0.3, fc * 1.4, 0.65) + vec3(1.0, 0.98, 0.94) * band * 0.45;
        float rim = smoothstep(0.006, 0.0005, abs(sdIn));
        body = mix(body, vec3(1.0, 0.97, 0.9) * 1.25, rim * 0.9);
        col = mix(col, body, smoothstep(0.0, 0.0025, sdIn) * inf.z);
      }
    }
  }

  outColor = vec4(clamp(col, 0.0, 1.0), 1.0);
}`;

export class Optics {
  constructor(w = 1920, h = 1080) {
    const c = document.createElement('canvas');
    c.width = w; c.height = h;
    this.canvas = c; this.w = w; this.h = h;
    const gl = c.getContext('webgl2', { alpha: false, antialias: false, depth: false, stencil: false, preserveDrawingBuffer: true, powerPreference: 'high-performance' });
    if (!gl) throw new Error('Optics: WebGL2 unavailable');
    this.gl = gl;
    const vs = this._compile(gl.VERTEX_SHADER, VS);
    const fs = this._compile(gl.FRAGMENT_SHADER, FS);
    const prog = gl.createProgram();
    gl.attachShader(prog, vs); gl.attachShader(prog, fs); gl.linkProgram(prog);
    if (!gl.getProgramParameter(prog, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(prog));
    this.prog = prog;
    gl.useProgram(prog);
    this.vao = gl.createVertexArray();
    gl.bindVertexArray(this.vao);
    this.u = {};
    for (const name of ['uRes', 'uT', 'uSeed', 'uVariant', 'uK', 'uMode', 'uLow', 'uMid', 'uHigh', 'uBg', 'uBg2', 'uMe', 'uMeHi', 'uYou', 'uQPos', 'uQInfo']) {
      this.u[name] = gl.getUniformLocation(prog, name === 'uQPos' ? 'uQPos[0]' : name === 'uQInfo' ? 'uQInfo[0]' : name);
    }
    this.qpos = new Float32Array(56 * 2);
    this.qinfo = new Float32Array(14 * 4);
    this.quads = Array.from({ length: 14 }, (_, i) => ({
      seed: i * 1.731 + 0.4, orbitR: 0.12 + (i % 5) * 0.13, phase: i * 2.399,
      w: 0.24 + (i % 3) * 0.08, h: 0.14 + ((i + 1) % 4) * 0.05,
      film: 300 + (i * 53) % 260, speed: 0.4 + (i % 4) * 0.16,
    }));
  }

  _compile(type, src) {
    const gl = this.gl, s = gl.createShader(type);
    gl.shaderSource(s, src); gl.compileShader(s);
    if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(s));
    return s;
  }

  _updateQuads(t, seed) {
    const asp = this.w / this.h;
    const sd = (seed % 97) * 0.03;
    const items = this.quads.map((q) => {
      const ang = t * q.speed * 0.7 + q.phase + sd;
      const tilt = 0.5 + 0.35 * Math.sin(t * q.speed * 1.2 + q.phase * 1.7);
      const roll = t * q.speed * 0.5 + q.seed * 2.0;
      const cx = Math.cos(ang) * q.orbitR * 2.1, cy = Math.sin(t * q.speed * 0.9 + q.phase) * 0.28, cz = Math.sin(ang) * q.orbitR * 1.4;
      const pts = [[-q.w / 2, -q.h / 2], [q.w / 2, -q.h / 2], [q.w / 2, q.h / 2], [-q.w / 2, q.h / 2]];
      const cr = Math.cos(roll), sr = Math.sin(roll), ct = Math.cos(tilt), st = Math.sin(tilt);
      const normal = rot3([0, 0, 1], roll, tilt);
      const camDist = 1.15;
      const outPts = pts.map(([lx, ly]) => {
        const x1 = lx * cr - ly * sr, y1 = lx * sr + ly * cr;
        const y2 = y1 * ct, z2 = y1 * st;
        const z3 = z2 + cz;
        const persp = camDist / (camDist + Math.max(-0.6, z3 + 0.3));
        return [(cx + x1 * persp) / asp, cy + y2 * persp];
      });
      return { pts: outPts, z: cz, info: [q.film, Math.abs(normal[2]), 0.95, roll] };
    });
    items.sort((a, b) => b.z - a.z);
    for (let i = 0; i < 14; i++) {
      const it = items[i];
      for (let k = 0; k < 4; k++) {
        this.qpos[(i * 4 + k) * 2] = it.pts[k][0];
        this.qpos[(i * 4 + k) * 2 + 1] = it.pts[k][1];
      }
      for (let k = 0; k < 4; k++) this.qinfo[i * 4 + k] = it.info[k];
    }
  }

  render(mode, t, opts = {}) {
    const gl = this.gl;
    gl.viewport(0, 0, this.w, this.h);
    gl.useProgram(this.prog);
    gl.bindVertexArray(this.vao);
    const pal = opts.pal || {};
    const u = this.u;
    gl.uniform2f(u.uRes, this.w, this.h);
    gl.uniform1f(u.uT, t);
    gl.uniform1f(u.uSeed, opts.seed ?? 0);
    gl.uniform1f(u.uVariant, opts.variant ?? 0);
    gl.uniform1f(u.uK, opts.k ?? 0);
    gl.uniform1i(u.uMode, mode);
    gl.uniform1f(u.uLow, opts.f?.low ?? 0.5);
    gl.uniform1f(u.uMid, opts.f?.mid ?? 0.5);
    gl.uniform1f(u.uHigh, opts.f?.high ?? 0.5);
    gl.uniform3fv(u.uBg, toRgb01(pal.bg || [10, 12, 24]));
    gl.uniform3fv(u.uBg2, toRgb01(pal.bg2 || [24, 28, 52]));
    gl.uniform3fv(u.uMe, toRgb01(pal.me || [110, 220, 255]));
    gl.uniform3fv(u.uMeHi, toRgb01(pal.meHi || [230, 255, 255]));
    gl.uniform3fv(u.uYou, toRgb01(pal.you || [255, 126, 182]));
    if (mode === 5) {
      this._updateQuads(t, opts.seed ?? 0);
      gl.uniform2fv(u.uQPos, this.qpos);
      gl.uniform4fv(u.uQInfo, this.qinfo);
    }
    gl.drawArrays(gl.TRIANGLES, 0, 3);
    return this.canvas;
  }
}

function rot3(v, roll, tilt) {
  const cr = Math.cos(roll), sr = Math.sin(roll), ct = Math.cos(tilt), st = Math.sin(tilt);
  const x1 = v[0] * cr - v[1] * sr, y1 = v[0] * sr + v[1] * cr, z1 = v[2];
  return [x1, y1 * ct - z1 * st, y1 * st + z1 * ct];
}
function toRgb01(c) {
  if (Array.isArray(c)) return [c[0] / 255, c[1] / 255, c[2] / 255];
  const h = String(c).replace('#', '');
  return [parseInt(h.slice(0, 2), 16) / 255, parseInt(h.slice(2, 4), 16) / 255, parseInt(h.slice(4, 6), 16) / 255];
}
