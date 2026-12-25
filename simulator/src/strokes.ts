import type { Point } from './wall'

// Messages for the wall. The format is described in lib/ChromanceCore/src/chromance/drawing.h.

export type Rgb = [red: number, green: number, blue: number]

/** The longest message the wall takes. */
const MAX_MESSAGE = 512

export function paint(from: Point, to: Point, [red, green, blue]: Rgb, radius: number): Uint8Array {
  const message = new Uint8Array(13)
  const view = new DataView(message.buffer)
  message.set([1, red, green, blue, Math.round(radius * 100)])
  ;[from.x, from.y, to.x, to.y].forEach((value, i) => view.setInt16(5 + 2 * i, Math.round(value * 1000), true))
  return message
}

export const clear = (): Uint8Array => Uint8Array.of(2)
export const setFading = (on: boolean): Uint8Array => Uint8Array.of(3, on ? 1 : 0)
export const finish = (): Uint8Array => Uint8Array.of(4)

/** Join instructions into as few messages as possible. */
export function pack(instructions: Uint8Array[]): Uint8Array<ArrayBuffer>[] {
  const messages: Uint8Array<ArrayBuffer>[] = []
  let parts: number[] = []
  for (const instruction of instructions) {
    if (parts.length + instruction.length > MAX_MESSAGE) {
      messages.push(Uint8Array.from(parts))
      parts = []
    }
    parts.push(...instruction)
  }
  if (parts.length > 0) messages.push(Uint8Array.from(parts))
  return messages
}
