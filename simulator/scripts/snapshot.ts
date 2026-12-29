// Renders an animation to a PNG without a browser, for quick feedback while writing one.
//
//   bun run snapshot                             list the animations
//   bun run snapshot rain 3.5                    one frame, 3.5 seconds in
//   bun run snapshot rain 1 2 4.5                several frames on one sheet
//   bun run snapshot rain --every 0.5 --count 12 evenly spaced frames, optionally with --from
//
//   bun run snapshot eve --clock 23:59:49 --every 1   New Year's Eve from then on, with the wall deciding what to show
//
// Options: --out file.png   where to save (default: snapshots/<animation>.png)
//          --seed 1         same seed, same picture
//          --clock 14:30    time of day, for Clock
//          --room 0.2       light in the room, 0 to 1
//          --width 480      width of each frame in pixels
//          --columns 4      frames per row
//          --no-build       skip recompiling the C++
//
// This runs the same C++ as the wall and uses the simulator's light model, drawn on the CPU. The paint texture is left
// out.

import { mkdirSync } from 'node:fs'
import { dirname, join, resolve } from 'node:path'
import { parseArgs } from 'node:util'
import { deflateSync } from 'node:zlib'
import { BOUNCE, EXPOSURE, JOINT_RADIUS, MARGIN, REACH, STANDOFF, TUBE_HALF_WIDTH } from '../src/look'
import { Wall } from '../src/wall'

const FRAME_RATE = 60
const simulator = resolve(import.meta.dir, '..')

const { values: options, positionals } = parseArgs({
  args: Bun.argv.slice(2),
  allowPositionals: true,
  options: {
    out: { type: 'string' },
    seed: { type: 'string', default: '1' },
    clock: { type: 'string' },
    room: { type: 'string', default: '0.2' },
    width: { type: 'string' },
    columns: { type: 'string', default: '4' },
    every: { type: 'string' },
    count: { type: 'string', default: '12' },
    from: { type: 'string', default: '0' },
    'no-build': { type: 'boolean', default: false },
  },
})

function fail(message: string): never {
  console.error(message)
  process.exit(1)
}

function number(name: string, text: string, min: number, max: number): number {
  const value = Number(text)
  if (text.trim() === '' || !(value >= min && value <= max)) fail(`${name} must be a number from ${min} to ${max}`)
  return value
}

if (!options['no-build']) {
  const build = Bun.spawnSync(['bun', join(simulator, 'scripts/build-wasm.ts')], { stderr: 'inherit' })
  if (build.exitCode !== 0) process.exit(1)
}

const wall = await Wall.load(await Bun.file(join(simulator, 'src/generated/chromance.wasm')).arrayBuffer())
const [wanted, ...timeArguments] = positionals
const plain = (text: string) => text.toLowerCase().replace(/[^a-z]/g, '')
const isEve = wanted === 'eve'
const animation = wall.animations.find(({ key }) => wanted && plain(key) === plain(wanted))
if (!animation && !isEve) {
  const list = wall.animations.map(({ key }) => `  ${key}`).join('\n')
  if (wanted) fail(`There is no animation called "${wanted}". Choose from:\n${list}`)
  console.log(`Usage: bun run snapshot <animation> [seconds...]\n\nAnimations:\n${list}`)
  process.exit(0)
}

let times = timeArguments.map((text) => number('A time', text, 0, 3600))
if (options.every) {
  const every = number('--every', options.every, 0.01, 600)
  const from = number('--from', options.from, 0, 3600)
  times = Array.from({ length: number('--count', options.count, 1, 100) }, (_, i) => from + i * every)
}
if (times.length === 0) times = [3]
times.sort((a, b) => a - b)

let secondsOfDay: number | undefined
if (options.clock) {
  const match = /^(\d{1,2}):(\d{2})(?::(\d{2}))?$/.exec(options.clock)
  if (!match) fail('--clock must look like 14:30 or 14:30:15')
  secondsOfDay = (Number(match[1]) * 60 + Number(match[2])) * 60 + Number(match[3] ?? 0)
}

// ---------------------------------------------------------------- picture geometry

const columns = Math.min(times.length, Math.round(number('--columns', options.columns, 1, 20)))
const width = Math.round(number('--width', options.width ?? (times.length === 1 ? '900' : '480'), 100, 2000))
const room = number('--room', options.room, 0, 1) ** 2

const halfWidth = Math.max(...wall.leds.map((led) => Math.abs(led.x))) + MARGIN
const halfHeight = Math.max(...wall.leds.map((led) => Math.abs(led.y))) + MARGIN
const scale = width / (2 * halfWidth) // pixels per strip length
const height = Math.round(2 * halfHeight * scale)

/** How far across a tube or joint each pixel is, from 0 in the middle to 1 at the edge. Negative for bare wall. */
const tube = new Float32Array(width * height).fill(-1)
/** How much of the pixel is tube. */
const cover = new Float32Array(width * height)
for (let y = 0; y < height; y++) {
  for (let x = 0; x < width; x++) {
    const px = (x + 0.5) / scale - halfWidth
    const py = (y + 0.5) / scale - halfHeight
    for (const { from, to } of wall.strips) {
      const dx = to.x - from.x
      const dy = to.y - from.y
      const along = Math.min(1, Math.max(0, (px - from.x) * dx + (py - from.y) * dy))
      const toTube = Math.hypot(px - from.x - along * dx, py - from.y - along * dy)
      const toJoint = Math.min(Math.hypot(px - from.x, py - from.y), Math.hypot(px - to.x, py - to.y))
      for (const [distance, radius] of [
        [toTube, TUBE_HALF_WIDTH],
        [toJoint, JOINT_RADIUS],
      ]) {
        const covered = Math.min(1, (radius - distance) * scale + 0.5)
        if (covered > cover[y * width + x]) {
          cover[y * width + x] = covered
          tube[y * width + x] = Math.min(1, distance / radius)
        }
      }
    }
  }
}

// ---------------------------------------------------------------- light

function drawLight(pixels: Uint16Array): Float32Array {
  const light = new Float32Array(width * height * 3)
  const reach = Math.ceil(REACH * scale)
  wall.leds.forEach((led, i) => {
    const [r, g, b] = [0, 1, 2].map((c) => (pixels[i * 3 + c] / 65535) * EXPOSURE)
    if (r + g + b === 0) return
    const cx = (led.x + halfWidth) * scale - 0.5
    const cy = (led.y + halfHeight) * scale - 0.5
    for (let y = Math.max(0, Math.floor(cy - reach)); y <= Math.min(height - 1, cy + reach); y++) {
      for (let x = Math.max(0, Math.floor(cx - reach)); x <= Math.min(width - 1, cx + reach); x++) {
        const squared = ((x - cx) ** 2 + (y - cy) ** 2) / (scale * scale)
        const window = 1 - squared / (REACH * REACH)
        if (window <= 0) continue
        const cosine2 = 1 / (1 + squared / (STANDOFF * STANDOFF))
        const strength = (cosine2 * cosine2 + BOUNCE / (1 + squared * 12)) * window * window
        const at = (y * width + x) * 3
        light[at] += r * strength
        light[at + 1] += g * strength
        light[at + 2] += b * strength
      }
    }
  })
  return light
}

/** Matches toScreen() in the simulator's shaders. */
function toScreen(light: number[]): number[] {
  const peak = Math.max(...light)
  const t = Math.min(1, Math.max(0, (peak - 0.8) / 4.2))
  const bleed = 0.22 * t * t * (3 - 2 * t)
  return light.map((value) => {
    const v = 1 - Math.exp(-(value + (peak - value) * bleed))
    return v < 0.0031308 ? 12.92 * v : 1.055 * v ** (1 / 2.4) - 0.055
  })
}

const PAINT = [0.72, 0.7, 0.66]
const LAMP = [1, 0.94, 0.86]

function drawPicture(pixels: Uint16Array, image: Uint8Array, left: number, top: number, stride: number): void {
  const light = drawLight(pixels)
  for (let y = 0; y < height; y++) {
    for (let x = 0; x < width; x++) {
      const i = y * width + x
      const glow = [light[i * 3], light[i * 3 + 1], light[i * 3 + 2]]
      const lamp = room * (1.15 - 0.5 * Math.hypot(x / width - 0.5, 1 - y / height - 0.7))
      let color = toScreen(glow.map((g, c) => PAINT[c] * 0.99 * (LAMP[c] * lamp + g)))
      if (cover[i] > 0) {
        const edge = tube[i] ** 2
        const dark = toScreen(glow.map((g) => 0.035 * room * (1.5 - edge) + g * 0.05 * edge * edge))
        color = color.map((value, c) => value + (dark[c] - value) * cover[i])
      }
      const at = ((top + y) * stride + left + x) * 3
      for (let c = 0; c < 3; c++) image[at + c] = Math.round(color[c] * 255)
    }
  }
}

// ---------------------------------------------------------------- labels and PNG

// 3x5 pixel characters, one octal digit per row.
const GLYPHS: Record<string, string> = {
  '0': '75557', '1': '26227', '2': '71747', '3': '71717', '4': '55711', '5': '74717', '6': '74757', '7': '71122',
  '8': '75757', '9': '75717', '.': '00002', s: '03636',
}

function drawLabel(text: string, image: Uint8Array, left: number, top: number, stride: number): void {
  const size = Math.max(2, Math.round(width / 200))
  ;[...text].forEach((character, n) => {
    const rows = GLYPHS[character] ?? '00000'
    for (let y = 0; y < 5 * size; y++) {
      for (let x = 0; x < 3 * size; x++) {
        if (!((Number(rows[Math.floor(y / size)]) >> (2 - Math.floor(x / size))) & 1)) continue
        image.fill(170, ((top + y) * stride + left + n * 4 * size + x) * 3, ((top + y) * stride + left + n * 4 * size + x) * 3 + 3)
      }
    }
  })
}

function encodePng(image: Uint8Array, imageWidth: number, imageHeight: number): Uint8Array {
  const rows = Buffer.alloc((imageWidth * 3 + 1) * imageHeight)
  for (let y = 0; y < imageHeight; y++) {
    rows.set(image.subarray(y * imageWidth * 3, (y + 1) * imageWidth * 3), y * (imageWidth * 3 + 1) + 1)
  }
  const chunk = (type: string, data: Uint8Array) => {
    const body = Buffer.concat([Buffer.from(type, 'latin1'), data])
    const length = Buffer.alloc(4)
    length.writeUInt32BE(data.length)
    const checksum = Buffer.alloc(4)
    checksum.writeUInt32BE(Bun.hash.crc32(body))
    return Buffer.concat([length, body, checksum])
  }
  const header = Buffer.alloc(13)
  header.writeUInt32BE(imageWidth, 0)
  header.writeUInt32BE(imageHeight, 4)
  header.set([8, 2], 8) // 8 bits per channel, RGB
  return Buffer.concat([
    Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]),
    chunk('IHDR', header),
    chunk('IDAT', deflateSync(rows)),
    chunk('IEND', Buffer.alloc(0)),
  ])
}

// ---------------------------------------------------------------- run the animation and save

const GAP = 6
const rowCount = Math.ceil(times.length / columns)
const sheetWidth = columns * (width + GAP) - GAP
const sheetHeight = rowCount * (height + GAP) - GAP
const sheet = new Uint8Array(sheetWidth * sheetHeight * 3)

wall.reset(Math.round(number('--seed', options.seed, 0, 4294967295)))
if (animation) {
  wall.choose(animation)
} else {
  const start = secondsOfDay ?? 86400 - 70
  wall.playEve(start > 43200 ? start - 86400 : start)
}
let step = 0
let pixels = wall.render(0, secondsOfDay)
times.forEach((time, n) => {
  for (; step < Math.round(time * FRAME_RATE); step++) {
    pixels = wall.render(1 / FRAME_RATE, secondsOfDay === undefined ? undefined : secondsOfDay + step / FRAME_RATE)
  }
  const left = (n % columns) * (width + GAP)
  const top = Math.floor(n / columns) * (height + GAP)
  drawPicture(pixels, sheet, left, top, sheetWidth)
  drawLabel(`${Number(time.toFixed(2))}s`, sheet, left + 10, top + 10, sheetWidth)
})

const out = resolve(options.out ?? join(simulator, `snapshots/${animation?.key ?? 'eve'}.png`))
mkdirSync(dirname(out), { recursive: true })
await Bun.write(out, encodePng(sheet, sheetWidth, sheetHeight))
console.log(out)
