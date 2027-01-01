import type { Wall } from './wall'

/** Runs on the audio thread: mixes the sound down to one channel and the rate the wall listens at, and posts it here. */
const TAP = `
registerProcessor('tap', class extends AudioWorkletProcessor {
  constructor({ processorOptions }) {
    super()
    this.ratio = sampleRate / processorOptions.rate
    this.sum = 0
    this.count = 0
    this.due = this.ratio
    this.out = []
  }
  process([input]) {
    const length = input[0]?.length ?? 0
    for (let i = 0; i < length; i++) {
      let sample = 0
      for (const channel of input) sample += channel[i] / input.length
      this.sum += sample
      this.count++
      if (--this.due <= 0) {
        this.out.push(this.sum / this.count)
        this.sum = this.count = 0
        this.due += this.ratio
      }
    }
    if (this.out.length >= 160) {
      this.port.postMessage(Float32Array.from(this.out))
      this.out = []
    }
    return true
  }
})`

/** Lets the wall hear a music file or the microphone. The sound stays in this browser. */
export class Ear {
  private context?: AudioContext
  private tap?: AudioWorkletNode
  private fromPlayer?: MediaElementAudioSourceNode
  private microphone?: { stream: MediaStream; source: MediaStreamAudioSourceNode }
  private file?: string

  constructor(
    private readonly wall: Wall,
    private readonly player: HTMLAudioElement,
  ) {
    for (const event of ['pause', 'ended', 'seeking']) player.addEventListener(event, () => wall.stopListening())
  }

  /** Play something, and let the wall hear it. Call from a click, or browsers refuse. */
  async play(source: string | File): Promise<void> {
    this.stop()
    await this.open()
    if (this.file) URL.revokeObjectURL(this.file)
    this.file = source instanceof File ? URL.createObjectURL(source) : undefined
    this.player.src = this.file ?? (source as string)
    await this.player.play()
  }

  async listen(): Promise<void> {
    this.stop()
    const { context, tap } = await this.open()
    // The browser's clean-up is meant for speech, and takes the music out.
    const stream = await navigator.mediaDevices.getUserMedia({
      audio: { echoCancellation: false, noiseSuppression: false, autoGainControl: false },
    })
    const source = context.createMediaStreamSource(stream)
    source.connect(tap)
    this.microphone = { stream, source }
  }

  get listening(): boolean {
    return this.microphone !== undefined
  }

  stop(): void {
    this.player.pause()
    this.microphone?.source.disconnect()
    for (const track of this.microphone?.stream.getTracks() ?? []) track.stop()
    this.microphone = undefined
    this.wall.stopListening()
  }

  private async open(): Promise<{ context: AudioContext; tap: AudioWorkletNode }> {
    if (!this.context || !this.tap || !this.fromPlayer) {
      const context = new AudioContext()
      const module = URL.createObjectURL(new Blob([TAP], { type: 'text/javascript' }))
      await context.audioWorklet.addModule(module)
      URL.revokeObjectURL(module)
      const tap = new AudioWorkletNode(context, 'tap', {
        numberOfOutputs: 0,
        processorOptions: { rate: this.wall.soundRate },
      })
      tap.port.onmessage = ({ data }: MessageEvent<Float32Array>) => {
        if (this.microphone || !this.player.paused) this.wall.hear(data)
      }
      this.context = context
      this.tap = tap
      this.fromPlayer = context.createMediaElementSource(this.player)
      this.fromPlayer.connect(context.destination)
      this.fromPlayer.connect(tap)
    }
    await this.context.resume()
    return { context: this.context, tap: this.tap }
  }
}
