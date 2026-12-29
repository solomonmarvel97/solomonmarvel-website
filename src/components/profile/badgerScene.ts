/**
 * Draws the rendered honey badger (tools/badger-render) at any head angle and any gaze.
 *
 * The renderer gives a coarse grid of head poses, each with a depth map. The shader takes the four
 * nearest poses, moves every pixel to where the 3D surface would be at the wanted angle, and blends
 * them, so the head turns smoothly. The eyeballs are rendered blank; iris, pupil and reflections are
 * painted here, so the eyes move on their own. All numbers below must match badger.cpp and pack.py.
 */
export const COLS = 11
export const ROWS = 5
export const W = 340
export const H = 286
export const MAX_YAW = 26
export const MAX_PITCH = 12
const BAND_TOP = Math.floor(H * 0.25)
const BAND_H = Math.floor(H * 0.65) - BAND_TOP

const VERTEX = `attribute vec2 a; varying vec2 v; void main() { v = vec2(a.x, 1. - a.y); gl_Position = vec4(a * 2. - 1., 0., 1.); }`

const FRAGMENT = `
precision highp float;
varying vec2 v;
uniform sampler2D uOpen, uShut, uMap;
uniform vec2 uHead;   // yaw, pitch in radians
uniform vec2 uGaze;   // eye turn inside the head
uniform float uLid;   // 0 open .. 1 shut
uniform float uPupil;

const vec2 GRID = vec2(${COLS}., ${ROWS}.);
const vec2 MAX = vec2(${MAX_YAW}., ${MAX_PITCH}.) * 3.14159265 / 180.;
const vec2 VIEW = vec2(2.62, 2.62 * ${H}. / ${W}.);
const vec2 BAND = vec2(${BAND_TOP}. / ${H}., ${BAND_H}. / ${H}.);
const vec3 CAM = vec3(0., .25, 8.5);
const vec3 PIVOT = vec3(0., -.25, -.25);
const float EYE_R = .172;

vec3 rotY(vec3 p, float a) { float c = cos(a), s = sin(a); return vec3(c * p.x + s * p.z, p.y, -s * p.x + c * p.z); }
vec3 rotX(vec3 p, float a) { float c = cos(a), s = sin(a); return vec3(p.x, c * p.y - s * p.z, s * p.y + c * p.z); }
vec3 rotZ(vec3 p, float a) { float c = cos(a), s = sin(a); return vec3(c * p.x - s * p.y, s * p.x + c * p.y, p.z); }
vec3 turn(vec3 p, vec2 h) { return rotY(rotX(p, h.y), h.x); }
vec3 unturn(vec3 p, vec2 h) { return rotX(rotY(p, -h.x), -h.y); }
vec3 onPlane(vec2 uv) { return vec3((uv.x - .5) * VIEW.x, (.5 - uv.y) * VIEW.y, .4); }
vec3 unproject(vec2 uv, float z) { vec3 d = onPlane(uv) - CAM; return CAM + d * ((z - CAM.z) / d.z); }
vec2 project(vec3 p) { vec3 d = p - CAM; vec3 q = CAM + d * ((.4 - CAM.z) / d.z); return vec2(q.x / VIEW.x + .5, .5 - q.y / VIEW.y); }
vec2 inCell(vec2 uv, vec2 cell) { return (cell + clamp(uv, vec2(.004), vec2(.996))) / GRID; }

float hash(vec2 p) { p = fract(p * vec2(123.34, 345.45)); p += dot(p, p + 34.345); return fract(p.x * p.y); }
float noise(vec2 p) {
  vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f);
  return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
float softbox(vec3 d, vec3 dir, vec2 size) {
  dir = normalize(dir); float k = dot(d, dir); if (k <= 0.) return 0.;
  vec3 t = normalize(cross(dir, vec3(0, 1, 0))), b = cross(dir, t);
  vec2 e = abs(vec2(dot(d, t), dot(d, b)) / k) - size;
  return (1. - smoothstep(-.05, .05, e.x)) * (1. - smoothstep(-.05, .05, e.y));
}
vec3 film(vec3 x) { x *= .92; x = clamp((x * (2.51 * x + .03)) / (x * (2.43 * x + .59) + .14), 0., 1.); return pow(x, vec3(1. / 2.2)); }

vec3 eye(vec2 uv, vec2 head, vec3 blank, float side) {
  vec3 centre = turn(vec3(side * .375, .070, .765) - PIVOT, head) + PIVOT;
  vec3 d = normalize(onPlane(uv) - CAM), w = CAM - centre;
  float b = dot(w, d), q = b * b - dot(w, w) + EYE_R * EYE_R;
  vec3 n = normalize(w + d * (-b - sqrt(max(q, 0.))));
  vec3 m = unturn(n, head);
  m = rotX(rotY(m, -uGaze.x - side * .04), -uGaze.y);
  float r = m.z < 0. ? 2. : length(m.xy), a = atan(m.y, m.x);
  // Fibres run outwards; |angle| hides the seam behind the left edge of the iris.
  float f1 = noise(vec2(abs(a) * 9., r * 4. + side)), f2 = noise(vec2(abs(a) * 24. + 7., r * 7.));
  vec3 iris = mix(vec3(.030, .011, .005), vec3(.250, .095, .028), smoothstep(uPupil - .05, .72, r) * (.45 + .5 * f1 * f2 + .3 * f2));
  iris *= 1. - .9 * smoothstep(.68, .84, r);
  iris *= 1. + .9 * smoothstep(-.1, .5, -m.y) * smoothstep(.3, .5, r);
  vec3 base = mix(vec3(.004, .003, .003), iris, smoothstep(uPupil - .02, uPupil + .025, r));
  base = mix(base, vec3(.20, .16, .145), smoothstep(.84, .93, r));
  vec3 light = pow(blank, vec3(2.2)) * 2.1;
  vec3 l = reflect(d, n);
  float fres = .04 + .96 * pow(1. - clamp(-dot(n, d), 0., 1.), 5.);
  vec3 shine = vec3(1., .955, .9) * 8.5 * softbox(l, vec3(-.75, .75, 1.), vec2(.42)) + vec3(.8, .9, 1.) * 2.6 * softbox(l, vec3(1., .1, .85), vec2(.5, .6)) + vec3(.2, .21, .24) * (l.y * .5 + .5);
  return film(base * light + shine * min(fres, .5) * smoothstep(.02, .22, max(blank.r, blank.g)));
}

vec4 pose(vec2 cell) {
  vec2 from = (cell / (GRID - 1.) * 2. - 1.) * MAX;
  // Find the point of this pose that ends up under the pixel.
  vec2 s = v; float onHead = 0.;
  for (int i = 0; i < 3; i++) {
    vec4 m = texture2D(uMap, inCell(s, cell));
    vec3 p = unproject(s, m.r * 3.2 - 1.5);
    vec3 q = turn(unturn(p - PIVOT, from), uHead) + PIVOT;
    s += (v - mix(project(p), project(q), m.g));
    onHead = m.g;
  }
  vec4 c = texture2D(uOpen, inCell(s, cell));
  float ball = texture2D(uMap, inCell(s, cell)).b;
  // Which eye, and where on it.
  vec3 left = turn(vec3(-.375, .070, .765) - PIVOT, from) + PIVOT, right = turn(vec3(.375, .070, .765) - PIVOT, from) + PIVOT;
  vec2 pl = project(left), pr = project(right);
  float side = distance(s, pl) < distance(s, pr) ? -1. : 1.;
  if (ball > .01) c.rgb = mix(c.rgb, eye(s, from, c.rgb / max(c.a, .01), side) * c.a, ball);
  if (uLid > .001) {
    vec2 b = vec2(s.x, (s.y - BAND.x) / BAND.y);
    vec4 lid = texture2D(uShut, inCell(b, cell));
    vec2 e = (s - (side < 0. ? pl : pr)) * VIEW / EYE_R;
    // The upper lid slides down over the ball; the fur around it follows.
    float edge = mix(-1.05, 1.15, uLid) - .16 * e.x * e.x;
    float near = 1. - smoothstep(1.15, 1.75, length(e));
    c = mix(c, lid, near * (1. - smoothstep(edge - .10, edge + .10, e.y)) * step(0., b.y) * step(b.y, 1.));
  }
  return c;
}

void main() {
  vec2 g = clamp((uHead / MAX * .5 + .5) * (GRID - 1.), vec2(0.), GRID - 1.);
  vec2 i = min(floor(g), GRID - 2.), f = smoothstep(.2, .8, g - i);
  vec4 c = vec4(0.);
  if (f.x < 1. && f.y < 1.) c += pose(i) * (1. - f.x) * (1. - f.y);
  if (f.x > 0. && f.y < 1.) c += pose(i + vec2(1, 0)) * f.x * (1. - f.y);
  if (f.x < 1. && f.y > 0.) c += pose(i + vec2(0, 1)) * (1. - f.x) * f.y;
  if (f.x > 0. && f.y > 0.) c += pose(i + vec2(1, 1)) * f.x * f.y;
  gl_FragColor = c;
}`

export interface BadgerPose {
  yaw: number
  pitch: number
  gazeX: number
  gazeY: number
  lid: number
  pupil: number
}

export interface BadgerScene {
  draw: (pose: BadgerPose) => void
  dispose: () => void
}

function loadImage(src: string) {
  const img = new Image()
  img.src = src
  return img.decode().then(() => img)
}

export async function createBadgerScene(canvas: HTMLCanvasElement): Promise<BadgerScene> {
  const images = await Promise.all(['/badger/turn.webp', '/badger/blink.webp', '/badger/map.webp'].map(loadImage))
  const context = canvas.getContext('webgl', { alpha: true, antialias: false, premultipliedAlpha: true })
  if (!context) throw new Error('WebGL is not available')
  const gl = context
  if (gl.getParameter(gl.MAX_TEXTURE_SIZE) < COLS * W) throw new Error('Texture too large for this device')

  const program = gl.createProgram()!
  for (const [type, source] of [[gl.VERTEX_SHADER, VERTEX], [gl.FRAGMENT_SHADER, FRAGMENT]] as const) {
    const shader = gl.createShader(type)!
    gl.shaderSource(shader, source)
    gl.compileShader(shader)
    if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(shader) ?? 'Shader failed')
    gl.attachShader(program, shader)
  }
  gl.linkProgram(program)
  if (!gl.getProgramParameter(program, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(program) ?? 'Link failed')
  gl.useProgram(program)

  gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer())
  gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([0, 0, 1, 0, 0, 1, 1, 1]), gl.STATIC_DRAW)
  const at = gl.getAttribLocation(program, 'a')
  gl.enableVertexAttribArray(at)
  gl.vertexAttribPointer(at, 2, gl.FLOAT, false, 0, 0)

  images.forEach((image, unit) => {
    gl.activeTexture(gl.TEXTURE0 + unit)
    gl.bindTexture(gl.TEXTURE_2D, gl.createTexture())
    gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, unit < 2)
    gl.pixelStorei(gl.UNPACK_COLORSPACE_CONVERSION_WEBGL, gl.NONE)
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, image)
    for (const [name, value] of [
      [gl.TEXTURE_MIN_FILTER, gl.LINEAR],
      [gl.TEXTURE_MAG_FILTER, gl.LINEAR],
      [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE],
      [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE],
    ]) gl.texParameteri(gl.TEXTURE_2D, name, value)
    gl.uniform1i(gl.getUniformLocation(program, ['uOpen', 'uShut', 'uMap'][unit]), unit)
  })

  const uniform = (name: string) => gl.getUniformLocation(program, name)
  const head = uniform('uHead')
  const gaze = uniform('uGaze')
  const lid = uniform('uLid')
  const pupil = uniform('uPupil')
  const rad = Math.PI / 180

  return {
    draw(p) {
      gl.viewport(0, 0, canvas.width, canvas.height)
      gl.uniform2f(head, p.yaw * rad, p.pitch * rad)
      gl.uniform2f(gaze, p.gazeX * rad, p.gazeY * rad)
      gl.uniform1f(lid, p.lid)
      gl.uniform1f(pupil, p.pupil)
      gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4)
    },
    dispose: () => gl.getExtension('WEBGL_lose_context')?.loseContext(),
  }
}
