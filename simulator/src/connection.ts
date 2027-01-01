import { pack } from './strokes'

export type Status = 'practice' | 'connecting' | 'live' | 'wallOff'

interface Handlers {
  onStatus(status: Status): void
  /** The whole drawing, after connecting. */
  onDrawing(saved: Uint8Array): void
  /** Someone else is drawing too. */
  onMessage(message: Uint8Array): void
}

const RETRY_MS = 1500
const STATUS_MS = 5000

/** The link to the wall that served this page. Elsewhere, such as on the public simulator, it stays in practice mode. */
export class Connection {
  private socket: WebSocket | undefined
  private waiting: Uint8Array[] = []

  constructor(private readonly handlers: Handlers) {}

  async start(): Promise<void> {
    // Browsers don't let a secure page talk to a plain local address, so that can only be the public copy.
    if (location.protocol !== 'http:') return this.handlers.onStatus('practice')
    // The wall can be too busy to answer at first. Until it does, people can practise.
    while ((await this.wallState()) === undefined) {
      this.handlers.onStatus('practice')
      await new Promise((resolve) => window.setTimeout(resolve, STATUS_MS))
    }
    this.connect()
    window.setInterval(() => void this.refreshStatus(), STATUS_MS)
  }

  /** Queue an instruction. Everything from one screen refresh goes out together, in flush(). */
  send(instruction: Uint8Array): void {
    if (this.live) this.waiting.push(instruction)
  }

  flush(): void {
    // When the WiFi can't keep up, hold on to strokes instead of piling them up in the browser.
    if (!this.socket || this.waiting.length === 0 || this.socket.bufferedAmount > 2048) return
    for (const message of pack(this.waiting)) this.socket.send(message)
    this.waiting = []
  }

  private get live(): boolean {
    return this.socket?.readyState === WebSocket.OPEN
  }

  private connect(): void {
    this.handlers.onStatus('connecting')
    const socket = new WebSocket(`ws://${location.host}/socket`)
    socket.binaryType = 'arraybuffer'
    socket.onopen = async () => {
      this.socket = socket
      await this.refreshStatus()
      const response = await fetch('./drawing').catch(() => undefined)
      if (response?.ok) this.handlers.onDrawing(new Uint8Array(await response.arrayBuffer()))
    }
    socket.onmessage = (event) => this.handlers.onMessage(new Uint8Array(event.data as ArrayBuffer))
    socket.onclose = () => {
      this.socket = undefined
      this.waiting = []
      this.handlers.onStatus('connecting')
      window.setTimeout(() => this.connect(), RETRY_MS)
    }
  }

  private async refreshStatus(): Promise<void> {
    const state = await this.wallState()
    if (this.live && state) this.handlers.onStatus(state === 'on' ? 'live' : 'wallOff')
  }

  private async wallState(): Promise<'on' | 'off' | undefined> {
    try {
      const response = await fetch('./status', { signal: AbortSignal.timeout(4000) })
      const { wall } = (await response.json()) as { wall?: unknown }
      return wall === 'on' || wall === 'off' ? wall : undefined
    } catch {
      return undefined
    }
  }
}
