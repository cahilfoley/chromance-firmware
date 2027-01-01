interface Exports {
  memory: WebAssembly.Memory
  _initialize?: () => void
  ledCount(): number
  stripCount(): number
  animationCount(): number
  animationNamePointer(index: number): number
  animationGroup(index: number): number
  ledX(led: number): number
  ledY(led: number): number
  stripEnd(strip: number, component: number): number
  reset(seed: number): void
  choose(index: number): void
  setTimeOfDay(seconds: number): void
  setNewYear(year: number): void
  playEve(seconds: number): void
  playParty(): void
  eveTime(): number
  shownAnimation(): number
  showPartCount(): number
  showPartName(index: number): number
  showPartStart(index: number): number
  render(dt: number): void
  pixelsPointer(): number
  drawBufferPointer(): number
  drawBufferSize(): number
  runDrawMessage(size: number): void
  loadDrawing(): void
  soundRate(): number
  soundBufferPointer(): number
  soundBufferSize(): number
  hearSound(count: number): void
  stopListening(): void
  heardTempo(): number
}

export interface Point {
  x: number
  y: number
}

/** In the order the WASM module numbers them. */
const GROUPS = ['everyday', 'christmas', 'australia', 'trial', 'newYear', 'halloween', 'party'] as const
export type Group = (typeof GROUPS)[number]

export interface AnimationInfo {
  index: number
  name: string
  /** Stable identifier for URLs, such as "rainbowWave". */
  key: string
  group: Group
}

function toKey(name: string): string {
  const joined = name.replace(/\s+/g, '')
  return joined.charAt(0).toLowerCase() + joined.slice(1)
}

function currentSecondsOfDay(): number {
  const now = new Date()
  return (now.getHours() * 60 + now.getMinutes()) * 60 + now.getSeconds() + now.getMilliseconds() / 1000
}

/** The year that begins at the New Year closest to today. */
function nearestNewYear(): number {
  const now = new Date()
  return now.getFullYear() + (now.getMonth() >= 6 ? 1 : 0)
}

/** The firmware's renderer, running in the browser. Positions are in strip lengths from the hub, with y down. */
export class Wall {
  readonly leds: Point[]
  readonly strips: { from: Point; to: Point }[]
  readonly animations: AnimationInfo[]
  /** The parts of the midnight show in order, with when they start in seconds after midnight. */
  readonly showParts: { name: string; start: number }[]

  private constructor(private readonly wasm: Exports) {
    this.leds = Array.from({ length: wasm.ledCount() }, (_, i) => ({ x: wasm.ledX(i), y: wasm.ledY(i) }))
    this.strips = Array.from({ length: wasm.stripCount() }, (_, i) => ({
      from: { x: wasm.stripEnd(i, 0), y: wasm.stripEnd(i, 1) },
      to: { x: wasm.stripEnd(i, 2), y: wasm.stripEnd(i, 3) },
    }))
    this.animations = Array.from({ length: wasm.animationCount() }, (_, index) => {
      const name = this.readString(wasm.animationNamePointer(index))
      return { index, name, key: toKey(name), group: GROUPS[wasm.animationGroup(index)] }
    })
    this.showParts = Array.from({ length: wasm.showPartCount() }, (_, i) => ({
      name: this.readString(wasm.showPartName(i)),
      start: wasm.showPartStart(i),
    }))
  }

  /** Start the compiled firmware core, chromance.wasm. */
  static async load(binary: ArrayBuffer): Promise<Wall> {
    const module = await WebAssembly.compile(binary)
    // The animations never touch the outside world. Any system calls the C++ library links in are for aborting.
    const imports: Record<string, Record<string, () => never>> = {}
    for (const { module: namespace, name } of WebAssembly.Module.imports(module)) {
      imports[namespace] ??= {}
      imports[namespace][name] = () => {
        throw new Error(`Unexpected system call from the animation core: ${name}`)
      }
    }
    const instance = await WebAssembly.instantiate(module, imports)
    const wasm = instance.exports as unknown as Exports
    wasm._initialize?.()
    return new Wall(wasm)
  }

  choose(animation: AnimationInfo): void {
    this.wasm.choose(animation.index)
  }

  /** Start again from power-on. The same seed always gives the same show. */
  reset(seed: number): void {
    this.wasm.reset(seed)
  }

  /**
   * Play the night of New Year's Eve from a number of seconds after midnight, negative before it. The wall decides what to
   * show, by the same rules as the real one. Choosing an animation ends it.
   */
  playEve(seconds: number): void {
    this.wasm.playEve(seconds)
  }

  /** Switch party mode on. The wall works through the party playlist. Choosing an animation ends it. */
  playParty(): void {
    this.wasm.playParty()
  }

  /** How far New Year's Eve has got, in seconds after midnight. */
  get eveTime(): number {
    return this.wasm.eveTime()
  }

  get shown(): AnimationInfo {
    return this.animations[this.wasm.shownAnimation()]
  }

  /** Advance by `dt` seconds and return the light from each LED as r, g, b, where 65535 is a channel at full power. */
  render(dt: number, secondsOfDay = currentSecondsOfDay()): Uint16Array {
    this.wasm.setTimeOfDay(secondsOfDay)
    this.wasm.setNewYear(nearestNewYear())
    this.wasm.render(dt)
    return new Uint16Array(this.wasm.memory.buffer, this.wasm.pixelsPointer(), this.leds.length * 3)
  }

  /** Carry out a message from strokes.ts, exactly as the wall does. */
  draw(message: Uint8Array): void {
    const size = this.wasm.drawBufferSize()
    if (message.length > size) throw new Error(`A drawing message can't be longer than ${size} bytes`)
    this.drawBuffer().set(message)
    this.wasm.runDrawMessage(message.length)
  }

  /** Samples per second that hear() expects. */
  get soundRate(): number {
    return this.wasm.soundRate()
  }

  /** Let the wall hear some sound, from -1 to 1. It goes through the same beat detector as on the real wall. */
  hear(samples: Float32Array): void {
    const size = this.wasm.soundBufferSize()
    for (let at = 0; at < samples.length; at += size) {
      const part = samples.subarray(at, at + size)
      new Float32Array(this.wasm.memory.buffer, this.wasm.soundBufferPointer(), size).set(part)
      this.wasm.hearSound(part.length)
    }
  }

  stopListening(): void {
    this.wasm.stopListening()
  }

  /** In beats per minute, or 0 if it hears no beat. */
  get heardTempo(): number {
    return this.wasm.heardTempo()
  }

  /** Replace the drawing with one that came from the wall. */
  loadDrawing(saved: Uint8Array): void {
    if (saved.length !== this.wasm.drawBufferSize()) throw new Error('This is not a saved drawing')
    this.drawBuffer().set(saved)
    this.wasm.loadDrawing()
  }

  private drawBuffer(): Uint8Array {
    return new Uint8Array(this.wasm.memory.buffer, this.wasm.drawBufferPointer(), this.wasm.drawBufferSize())
  }

  private readString(pointer: number): string {
    const bytes = new Uint8Array(this.wasm.memory.buffer, pointer)
    return new TextDecoder().decode(bytes.slice(0, bytes.indexOf(0)))
  }
}
