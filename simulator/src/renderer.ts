import { BOUNCE, EXPOSURE, JOINT_RADIUS, MARGIN, REACH, STANDOFF, TUBE_HALF_WIDTH } from './look'
import type { Point, Wall } from './wall'

// How the picture is made. All light is linear until the last step, so colours mix the way real light does.
//   1. Add up the light that each LED throws on the wall, into floating point textures. The bright spot around an LED is
//      small and needs detail. The faint glow beyond it is wide but smooth, so it goes in a much coarser texture.
//   2. Light the wall with that plus the room, then convert to screen colours the way a camera would.
//   3. Draw the tubes on top. The LEDs face the wall, so tubes are silhouettes that catch a little light at the edges.

const PIXELS_PER_STRIP = 125
/** Where the bright spot hands over to the wide glow, in strips. */
const SPOT_REACH = 0.4
/** Resolution of the two light textures, as a fraction of the picture. */
const SPOT_DETAIL = 1 / 2
const GLOW_DETAIL = 1 / 6

const LED_VERTEX = `#version 300 es
layout(location = 0) in vec2 corner;
layout(location = 1) in vec2 position;
layout(location = 2) in vec3 color;
uniform vec2 scale;
uniform float brightness;
uniform float reach;
out vec2 offset;
flat out vec3 light;
void main() {
  offset = corner * reach;
  light = color * brightness;
  gl_Position = vec4((position + offset) * scale, 0.0, 1.0);
}`

const LED_FRAGMENT = `#version 300 es
precision highp float;
in vec2 offset;
flat in vec3 light;
uniform bool glow;
out vec4 result;
float fade(float squared, float reach) {
  float window = max(0.0, 1.0 - squared / (reach * reach));
  return window * window;
}
void main() {
  // A flat emitter facing a flat wall: brightness falls with the fourth power of the cosine of the angle.
  float squared = dot(offset, offset);
  float cosine2 = 1.0 / (1.0 + squared / float(${STANDOFF * STANDOFF}));
  float direct = cosine2 * cosine2;
  // Light that has bounced around between wall and tube spreads much wider.
  float bounced = ${BOUNCE} / (1.0 + squared * 12.0);
  float spot = direct * fade(squared, float(${SPOT_REACH}));
  float all = (direct + bounced) * fade(squared, float(${REACH}));
  result = vec4(light * (glow ? all - spot : spot), 1.0);
}`

const SCREEN_COLOR = `
vec3 toScreen(vec3 light) {
  // Very bright light bleeds into the other channels, as it does in an eye or a camera.
  float peak = max(light.r, max(light.g, light.b));
  light = mix(light, vec3(peak), 0.22 * smoothstep(0.8, 5.0, peak));
  light = 1.0 - exp(-light);
  return mix(12.92 * light, 1.055 * pow(light, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, light));
}`

const WALL_VERTEX = `#version 300 es
layout(location = 0) in vec2 corner;
out vec2 uv;
void main() {
  uv = corner * 0.5 + 0.5;
  gl_Position = vec4(corner, 0.0, 1.0);
}`

const HASH = `
float hash(vec2 p) {
  p = fract(p * vec2(123.34, 456.21));
  p += dot(p, p + 45.32);
  return fract(p.x * p.y);
}`

/** Faint paint roller texture. Drawn once, because it never changes. */
const PAINT_FRAGMENT = `#version 300 es
precision highp float;
in vec2 uv;
uniform vec2 size;
out vec4 result;
${HASH}
float noise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
void main() {
  vec2 p = uv * size;
  result = vec4(noise(p * 55.0) * 0.6 + noise(p * 120.0) * 0.4, 0.0, 0.0, 1.0);
}`

const WALL_FRAGMENT = `#version 300 es
precision highp float;
in vec2 uv;
uniform sampler2D spotMap;
uniform sampler2D glowMap;
uniform sampler2D paintMap;
uniform float room;
out vec4 result;
${SCREEN_COLOR}
${HASH}
void main() {
  vec3 light = texture(spotMap, uv).rgb + texture(glowMap, uv).rgb;
  vec3 paint = vec3(0.72, 0.70, 0.66) * (0.95 + 0.08 * texture(paintMap, uv).r);
  float lamp = room * (1.15 - 0.5 * length(uv - vec2(0.5, 0.7)));
  vec3 color = toScreen(paint * (vec3(1.0, 0.94, 0.86) * lamp + light));
  // A touch of noise hides the banding that slow dark gradients would show on an 8-bit screen.
  result = vec4(color + (hash(gl_FragCoord.xy) - 0.5) / 255.0, 1.0);
}`

const TUBE_VERTEX = `#version 300 es
layout(location = 0) in vec2 position;
layout(location = 1) in float across;
uniform vec2 scale;
out float side;
out vec2 uv;
void main() {
  side = across;
  gl_Position = vec4(position * scale, 0.0, 1.0);
  uv = gl_Position.xy * 0.5 + 0.5;
}`

const TUBE_FRAGMENT = `#version 300 es
precision highp float;
in float side;
in vec2 uv;
uniform sampler2D spotMap;
uniform sampler2D glowMap;
uniform float room;
out vec4 result;
${SCREEN_COLOR}
void main() {
  float edge = side * side;
  vec3 wallGlow = texture(spotMap, uv).rgb + texture(glowMap, uv).rgb;
  result = vec4(toScreen(vec3(0.035) * room * (1.5 - edge) + wallGlow * 0.05 * edge * edge), 1.0);
}`

type Uniforms = Record<string, WebGLUniformLocation | null>
interface Program {
  program: WebGLProgram
  uniforms: Uniforms
}

/** A texture that can be drawn into. */
interface Target {
  framebuffer: WebGLFramebuffer
  texture: WebGLTexture
  width: number
  height: number
}

export class Renderer {
  /** LED brightness, from 0 to 1. */
  brightness = 1
  /** Light in the room, from 0 (dark) to 1 (daylight). */
  room = 0.2

  private readonly gl: WebGL2RenderingContext
  private readonly led: Program
  private readonly wall: Program
  private readonly tube: Program
  private readonly ledVertices: WebGLVertexArrayObject
  private readonly tubeVertices: WebGLVertexArrayObject
  private readonly tubeVertexCount: number
  private readonly colors: WebGLBuffer
  private readonly ledCount: number
  private readonly halfWidth: number
  private readonly halfHeight: number
  private readonly spotMap: Target
  private readonly glowMap: Target

  constructor(
    private readonly canvas: HTMLCanvasElement,
    wall: Wall,
  ) {
    const gl = canvas.getContext('webgl2', { antialias: true, alpha: false })
    // Either one allows drawing into half-float textures. iPhones may only have the second.
    if (!gl || !(gl.getExtension('EXT_color_buffer_float') ?? gl.getExtension('EXT_color_buffer_half_float'))) {
      throw new Error('This simulator needs a browser with WebGL 2 and floating point textures')
    }
    this.gl = gl
    // Phones may take the graphics away from a page in the background. Without this the picture would stay black.
    canvas.addEventListener('webglcontextlost', (event) => event.preventDefault())
    canvas.addEventListener('webglcontextrestored', () => window.location.reload())
    this.ledCount = wall.leds.length

    const halfWidth = Math.max(...wall.leds.map((led) => Math.abs(led.x))) + MARGIN
    const halfHeight = Math.max(...wall.leds.map((led) => Math.abs(led.y))) + MARGIN
    this.halfWidth = halfWidth
    this.halfHeight = halfHeight
    const size: [number, number] = [2 * halfWidth, 2 * halfHeight]
    const scale: [number, number] = [1 / halfWidth, -1 / halfHeight]

    const width = Math.round(size[0] * PIXELS_PER_STRIP)
    const height = Math.round(size[1] * PIXELS_PER_STRIP)
    // No more detail than the screen can show, whichever way up it is held. On a phone that saves a lot of work.
    const density = window.devicePixelRatio || 1
    const shown = (Math.max(window.innerWidth, window.innerHeight * (width / height)) * density) / width
    const resolution = Math.min(2, Math.max(1, density), Math.max(0.75, shown))
    canvas.width = Math.round(width * resolution)
    canvas.height = Math.round(height * resolution)
    document.documentElement.style.setProperty('--ratio', String(width / height))

    this.led = this.link(LED_VERTEX, LED_FRAGMENT, ['scale', 'brightness', 'reach', 'glow'])
    this.wall = this.link(WALL_VERTEX, WALL_FRAGMENT, ['spotMap', 'glowMap', 'paintMap', 'room'])
    this.tube = this.link(TUBE_VERTEX, TUBE_FRAGMENT, ['scale', 'spotMap', 'glowMap', 'room'])
    for (const { program, uniforms } of [this.led, this.tube]) {
      gl.useProgram(program)
      gl.uniform2f(uniforms.scale, ...scale)
    }

    // One quad per LED, whose first four vertices double as the full-screen quad. Only the colours ever change.
    this.ledVertices = gl.createVertexArray()!
    gl.bindVertexArray(this.ledVertices)
    this.attribute(0, 2, [-1, -1, 1, -1, -1, 1, 1, 1])
    this.attribute(1, 2, wall.leds.flatMap((led) => [led.x, led.y]))
    gl.vertexAttribDivisor(1, 1)
    this.colors = gl.createBuffer()!
    gl.bindBuffer(gl.ARRAY_BUFFER, this.colors)
    gl.bufferData(gl.ARRAY_BUFFER, this.ledCount * 6, gl.DYNAMIC_DRAW)
    gl.enableVertexAttribArray(2)
    gl.vertexAttribPointer(2, 3, gl.UNSIGNED_SHORT, true, 0, 0)
    gl.vertexAttribDivisor(2, 1)

    this.tubeVertices = gl.createVertexArray()!
    gl.bindVertexArray(this.tubeVertices)
    const tubes = tubeTriangles(wall)
    this.tubeVertexCount = tubes.across.length
    this.attribute(0, 2, tubes.positions)
    this.attribute(1, 1, tubes.across)

    this.spotMap = this.target(gl.RGBA16F, width * SPOT_DETAIL, height * SPOT_DETAIL)
    this.glowMap = this.target(gl.RGBA16F, width * GLOW_DETAIL, height * GLOW_DETAIL)
    const paintMap = this.target(gl.R8, canvas.width, canvas.height)

    const paint = this.link(WALL_VERTEX, PAINT_FRAGMENT, ['size'])
    this.drawInto(paintMap)
    gl.useProgram(paint.program)
    gl.uniform2f(paint.uniforms.size, ...size)
    gl.bindVertexArray(this.ledVertices)
    gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4)

    // Every texture keeps its own unit from here on.
    ;[this.spotMap, this.glowMap, paintMap].forEach(({ texture }, unit) => {
      gl.activeTexture(gl.TEXTURE0 + unit)
      gl.bindTexture(gl.TEXTURE_2D, texture)
    })
    for (const { program, uniforms } of [this.wall, this.tube]) {
      gl.useProgram(program)
      gl.uniform1i(uniforms.spotMap, 0)
      gl.uniform1i(uniforms.glowMap, 1)
      if (uniforms.paintMap) gl.uniform1i(uniforms.paintMap, 2)
    }
  }

  /** The place on the wall under a point on the screen, in strip lengths from the hub. */
  toWall(clientX: number, clientY: number): Point {
    const box = this.canvas.getBoundingClientRect()
    return {
      x: (((clientX - box.left) / box.width) * 2 - 1) * this.halfWidth,
      y: (((clientY - box.top) / box.height) * 2 - 1) * this.halfHeight,
    }
  }

  render(pixels: Uint16Array): void {
    const { gl } = this

    gl.enable(gl.BLEND)
    gl.blendFunc(gl.ONE, gl.ONE)
    gl.useProgram(this.led.program)
    gl.uniform1f(this.led.uniforms.brightness, this.brightness * EXPOSURE)
    gl.bindVertexArray(this.ledVertices)
    gl.bindBuffer(gl.ARRAY_BUFFER, this.colors)
    gl.bufferSubData(gl.ARRAY_BUFFER, 0, pixels)
    this.addLight(this.spotMap, SPOT_REACH, false)
    this.addLight(this.glowMap, REACH, true)
    gl.disable(gl.BLEND)

    gl.bindFramebuffer(gl.FRAMEBUFFER, null)
    gl.viewport(0, 0, this.canvas.width, this.canvas.height)
    const room = this.room * this.room // finer control at the dark end
    gl.useProgram(this.wall.program)
    gl.uniform1f(this.wall.uniforms.room, room)
    gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4)

    gl.useProgram(this.tube.program)
    gl.uniform1f(this.tube.uniforms.room, room)
    gl.bindVertexArray(this.tubeVertices)
    gl.drawArrays(gl.TRIANGLES, 0, this.tubeVertexCount)
  }

  /** Draw every LED's light, out to `reach`, into an empty texture. */
  private addLight(target: Target, reach: number, glow: boolean): void {
    const { gl } = this
    this.drawInto(target)
    gl.clearColor(0, 0, 0, 1)
    gl.clear(gl.COLOR_BUFFER_BIT)
    gl.uniform1f(this.led.uniforms.reach, reach)
    gl.uniform1i(this.led.uniforms.glow, glow ? 1 : 0)
    gl.drawArraysInstanced(gl.TRIANGLE_STRIP, 0, 4, this.ledCount)
  }

  private drawInto({ framebuffer, width, height }: Target): void {
    this.gl.bindFramebuffer(this.gl.FRAMEBUFFER, framebuffer)
    this.gl.viewport(0, 0, width, height)
  }

  private target(format: number, wantedWidth: number, wantedHeight: number): Target {
    const { gl } = this
    const width = Math.ceil(wantedWidth)
    const height = Math.ceil(wantedHeight)
    const texture = gl.createTexture()!
    gl.bindTexture(gl.TEXTURE_2D, texture)
    gl.texStorage2D(gl.TEXTURE_2D, 1, format, width, height)
    for (const [name, value] of [
      [gl.TEXTURE_MIN_FILTER, gl.LINEAR],
      [gl.TEXTURE_MAG_FILTER, gl.LINEAR],
      [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE],
      [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE],
    ]) {
      gl.texParameteri(gl.TEXTURE_2D, name, value)
    }
    const framebuffer = gl.createFramebuffer()!
    gl.bindFramebuffer(gl.FRAMEBUFFER, framebuffer)
    gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, texture, 0)
    return { framebuffer, texture, width, height }
  }

  private attribute(location: number, size: number, data: number[]): void {
    const { gl } = this
    gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer())
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(data), gl.STATIC_DRAW)
    gl.enableVertexAttribArray(location)
    gl.vertexAttribPointer(location, size, gl.FLOAT, false, 0, 0)
  }

  private link(vertexSource: string, fragmentSource: string, uniformNames: string[]): Program {
    const { gl } = this
    const program = gl.createProgram()!
    for (const [type, source] of [
      [gl.VERTEX_SHADER, vertexSource],
      [gl.FRAGMENT_SHADER, fragmentSource],
    ] as const) {
      const shader = gl.createShader(type)!
      gl.shaderSource(shader, source)
      gl.compileShader(shader)
      if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) {
        throw new Error(gl.getShaderInfoLog(shader) ?? 'Shader failed to compile')
      }
      gl.attachShader(program, shader)
    }
    gl.linkProgram(program)
    if (!gl.getProgramParameter(program, gl.LINK_STATUS)) {
      throw new Error(gl.getProgramInfoLog(program) ?? 'Shader failed to link')
    }
    const uniforms: Uniforms = {}
    for (const name of uniformNames) uniforms[name] = gl.getUniformLocation(program, name)
    return { program, uniforms }
  }
}

/** Triangles for every tube and hexagonal joint. `across` runs from -1 to 1 over a tube, for shading. */
function tubeTriangles(wall: Wall): { positions: number[]; across: number[] } {
  const positions: number[] = []
  const across: number[] = []
  const joints = new Map<string, Point>()

  for (const { from, to } of wall.strips) {
    // Strips are one unit long, so the difference between the ends is already a unit vector.
    const nx = -(to.y - from.y) * TUBE_HALF_WIDTH
    const ny = (to.x - from.x) * TUBE_HALF_WIDTH
    const a = [from.x + nx, from.y + ny]
    const b = [from.x - nx, from.y - ny]
    const c = [to.x + nx, to.y + ny]
    const d = [to.x - nx, to.y - ny]
    positions.push(...a, ...b, ...c, ...b, ...d, ...c)
    across.push(1, -1, 1, -1, -1, 1)
    for (const node of [from, to]) joints.set(`${node.x.toFixed(3)},${node.y.toFixed(3)}`, node)
  }

  for (const { x, y } of joints.values()) {
    for (let i = 0; i < 6; i++) {
      const start = (Math.PI / 3) * i
      const end = start + Math.PI / 3
      positions.push(x, y)
      positions.push(x + JOINT_RADIUS * Math.cos(start), y + JOINT_RADIUS * Math.sin(start))
      positions.push(x + JOINT_RADIUS * Math.cos(end), y + JOINT_RADIUS * Math.sin(end))
      across.push(0, 1, 1)
    }
  }
  return { positions, across }
}
