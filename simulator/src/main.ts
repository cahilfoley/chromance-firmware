import wasmUrl from './generated/chromance.wasm?url'
import { Renderer } from './renderer'
import { Wall, type AnimationInfo } from './wall'

function element<T extends HTMLElement>(id: string): T {
  const found = document.getElementById(id)
  if (!found) throw new Error(`Missing element #${id}`)
  return found as T
}

const wall = await Wall.load(await (await fetch(wasmUrl)).arrayBuffer())
const renderer = new Renderer(element<HTMLCanvasElement>('canvas'), wall)
element('ledCount').textContent = String(wall.leds.length)

// Animation buttons, holiday ones first. The keys 1-9 and 0 pick the first ten.
const ordered = [...wall.animations].sort((a, b) => Number(b.festive) - Number(a.festive))
const buttons = new Map<AnimationInfo, HTMLButtonElement>()

ordered.forEach((animation, position) => {
  const button = document.createElement('button')
  button.className = 'anim-btn'
  if (position < 10) {
    const key = document.createElement('span')
    key.className = 'btn-key'
    key.textContent = String((position + 1) % 10)
    button.append(key)
  }
  const label = document.createElement('span')
  label.className = 'btn-text'
  label.textContent = animation.name.replace(/^Christmas | (Pulses|Wave|Mode)$/g, '')
  button.title = animation.name
  button.append(label)
  button.addEventListener('click', () => select(animation))
  element(animation.festive ? 'holidayAnimations' : 'effectAnimations').append(button)
  buttons.set(animation, button)
})

function select(animation: AnimationInfo): void {
  wall.choose(animation)
  element('animationName').textContent = animation.name
  for (const [other, button] of buttons) button.classList.toggle('active', other === animation)

  const url = new URL(window.location.href)
  url.searchParams.set('animation', animation.key)
  window.history.replaceState({}, '', url)
}

document.addEventListener('keydown', (event) => {
  if (event.ctrlKey || event.metaKey || event.altKey || !/^[0-9]$/.test(event.key)) return
  const animation = ordered[(Number(event.key) + 9) % 10]
  if (animation) select(animation)
})

function slider(id: string, apply: (fraction: number) => void): void {
  const input = element<HTMLInputElement>(id)
  const update = () => {
    apply(Number(input.value) / 100)
    element(`${id}Value`).textContent = input.value
  }
  input.addEventListener('input', update)
  update()
}
slider('brightness', (fraction) => (renderer.brightness = fraction))
slider('room', (fraction) => (renderer.room = fraction))

const requested = new URLSearchParams(window.location.search).get('animation')
select(wall.animations.find((animation) => animation.key === requested) ?? ordered[0])

let lastFrame = performance.now()
let framesSince = lastFrame
let frames = 0

function animate(now: number): void {
  renderer.render(wall.render((now - lastFrame) / 1000))
  lastFrame = now

  frames++
  if (now - framesSince > 1000) {
    element('fps').textContent = `${frames} fps`
    frames = 0
    framesSince = now
  }
  requestAnimationFrame(animate)
}
requestAnimationFrame(animate)
