import wasmUrl from './generated/chromance.wasm?url'
import { Renderer } from './renderer'
import { Wall, type AnimationInfo, type Group } from './wall'

function element<T extends HTMLElement>(id: string): T {
  const found = document.getElementById(id)
  if (!found) throw new Error(`Missing element #${id}`)
  return found as T
}

/** The groups in the order they are listed. */
const GROUPS: [Group, string][] = [
  ['trial', 'New: keep it?'],
  ['newYear', 'New Year'],
  ['australia', 'Australia Day'],
  ['halloween', 'Halloween'],
  ['christmas', 'Christmas'],
  ['everyday', 'Everyday'],
]

/** Places to start watching New Year's Eve, in seconds after midnight. */
const EVE_MOMENTS: [string, number][] = [
  ['11:54:45 pm, just before', -315],
  ['11:57 pm, filling up', -180],
  ['11:58:50 pm, last minute', -70],
  ['11:59:45 pm, last seconds', -15],
  ['12:00:08 am, the show', 8],
  ['12:02:28 am, finale', 148],
  ['12:02:50 am, what comes after', 170],
]

function clockText(secondsAfterMidnight: number): string {
  const total = Math.floor(secondsAfterMidnight + 86400) % 86400
  const two = (value: number) => String(value).padStart(2, '0')
  const hour = Math.floor(total / 3600)
  return `${hour % 12 || 12}:${two(Math.floor(total / 60) % 60)}:${two(total % 60)} ${hour < 12 ? 'am' : 'pm'}`
}

/** What to look for in the animations that are new. */
const NOTES: Record<string, string> = {
  cubeThread: 'A cube\'s outline unwinds into one long thread and winds itself around another cube.',
  christmasCubeThread: 'Cube Thread in red, green, white and gold.',
  newYearCountdown: 'The last 70 seconds and the midnight show, over and over. On the night it follows the clock.',
  murmuration: 'Particles make a shape, take off as a flock and settle into the next. They fly over the gaps.',
  cubeSwing: 'Lit edges swing round three cubes together, one way and then the other, never quite stopping.',
  newYearFireworks: 'Rockets burst in party colours and leave crackling sparks.',
  spookyPulses: 'Bursts take turns: all orange, then all purple.',
  spiderWeb: 'A web spins itself from the centre, then a spider scuttles about and makes it tremble.',
  pumpkinHead: 'A giant jack-o\'-lantern with a flickering candle. Watch for the wink.',
  champagne: 'Bubbles rise through gold and pop at the top.',
  christmasCubeZip: 'Cube Zip in red, green, white and gold.',
  cubeZip: 'A cube snaps shut and flings a spark across the wall. The next cube opens where it lands.',
  cubeStack: 'Cubes fill with colour from the bottom up, light sweeps over them, then they drain.',
  cubeDisco: 'Every cube has its own colour, and a few swap on each beat.',
  cubeSpin: 'A beam turns inside every cube.',
  greenAndGold: 'Green and gold pulses leave together.',
  goldenWattle: 'Gold blossoms open and fade on green branches.',
  unionJack: 'The crosses on blue, rippling like cloth.',
  christmasSparkle: 'Quicker now, with three times the lights and a white glint.',
  kangaroo: 'Hopping over grass and red earth. The tail lifts in the air.',
  australianFlag: 'The Jack and the big star on the left, the Southern Cross on the right.',
  aussieFireworks: 'Green and gold rockets climb the strips, burst and crackle.',
  candyCanePulses: 'White, green and red now leave together.',
}

async function start(): Promise<void> {
  const wall = await Wall.load(await (await fetch(wasmUrl)).arrayBuffer())
  const renderer = new Renderer(element<HTMLCanvasElement>('canvas'), wall)
  element('ledCount').textContent = String(wall.leds.length)

  const ordered: AnimationInfo[] = []
  const buttons = new Map<AnimationInfo, HTMLButtonElement>()
  for (const [group, title] of GROUPS) {
    // Drawing has a page of its own.
    const members = wall.animations.filter((animation) => animation.group === group && animation.key !== 'liveDraw')
    if (members.length === 0) continue
    const heading = document.createElement('h2')
    heading.textContent = title
    const grid = document.createElement('div')
    grid.className = 'buttons'
    for (const animation of members) {
      const button = document.createElement('button')
      button.className = 'animation'
      button.textContent = animation.name
      button.addEventListener('click', () => select(animation))
      grid.append(button)
      buttons.set(animation, button)
      ordered.push(animation)
    }
    const section = document.createElement('section')
    section.className = 'group'
    section.dataset.group = group
    section.append(heading, grid)
    element('groups').append(section)
  }

  const eveButtons = new Map<number, HTMLButtonElement>()
  let eve = false
  for (const [label, seconds] of EVE_MOMENTS) {
    const button = document.createElement('button')
    button.className = 'animation'
    button.textContent = label
    button.addEventListener('click', () => playEve(seconds))
    element('eve').append(button)
    eveButtons.set(seconds, button)
  }

  let current = ordered[0]

  function select(animation: AnimationInfo): void {
    current = animation
    eve = false
    for (const button of eveButtons.values()) button.classList.remove('active')
    wall.choose(animation)
    element('animationName').textContent = animation.name
    element('animationNote').textContent = NOTES[animation.key] ?? ''
    for (const [other, button] of buttons) {
      button.classList.toggle('active', other === animation)
      button.setAttribute('aria-pressed', String(other === animation))
    }
    buttons.get(animation)?.scrollIntoView({ block: 'nearest', behavior: 'smooth' })

    const url = new URL(window.location.href)
    url.searchParams.set('animation', animation.key)
    url.searchParams.delete('eve')
    window.history.replaceState({}, '', url)
  }

  function playEve(seconds: number): void {
    eve = true
    wall.playEve(seconds)
    for (const button of buttons.values()) {
      button.classList.remove('active')
      button.setAttribute('aria-pressed', 'false')
    }
    for (const [other, button] of eveButtons) button.classList.toggle('active', other === seconds)

    const url = new URL(window.location.href)
    url.searchParams.set('eve', String(seconds))
    url.searchParams.delete('animation')
    window.history.replaceState({}, '', url)
  }

  function showEveClock(): void {
    const clock = clockText(wall.eveTime)
    const note = `New Year's Eve: ${wall.shown.name}`
    if (element('animationName').textContent !== clock) element('animationName').textContent = clock
    if (element('animationNote').textContent !== note) element('animationNote').textContent = note
  }

  function step(by: number): void {
    select(ordered[(ordered.indexOf(current) + by + ordered.length) % ordered.length])
  }

  element('previous').addEventListener('click', () => step(-1))
  element('next').addEventListener('click', () => step(1))
  document.addEventListener('keydown', (event) => {
    if (event.ctrlKey || event.metaKey || event.altKey || event.target instanceof HTMLInputElement) return
    if (event.key === 'ArrowLeft') step(-1)
    if (event.key === 'ArrowRight') step(1)
  })
  onSwipe(element('canvas'), step)

  slider('brightness', (fraction) => (renderer.brightness = fraction))
  slider('room', (fraction) => (renderer.room = fraction))

  const parameters = new URLSearchParams(window.location.search)
  const eveStart = parameters.get('eve')
  if (eveStart !== null && Math.abs(Number(eveStart)) <= 12 * 3600) {
    playEve(Number(eveStart))
  } else {
    select(ordered.find((animation) => animation.key === parameters.get('animation')) ?? current)
  }

  let lastFrame = performance.now()
  let framesSince = lastFrame
  let frames = 0

  function animate(now: number): void {
    renderer.render(wall.render((now - lastFrame) / 1000))
    lastFrame = now
    if (eve) showEveClock()

    frames++
    if (now - framesSince > 1000) {
      element('fps').textContent = `${frames} fps`
      frames = 0
      framesSince = now
    }
    requestAnimationFrame(animate)
  }
  requestAnimationFrame(animate)
}

/** Swiping left brings on the next one, like turning a page. */
function onSwipe(target: HTMLElement, step: (by: number) => void): void {
  let from: { x: number; y: number } | undefined
  target.addEventListener('pointerdown', (event) => {
    from = event.isPrimary && event.pointerType === 'touch' ? { x: event.clientX, y: event.clientY } : undefined
  })
  target.addEventListener('pointerup', (event) => {
    if (!from) return
    const across = event.clientX - from.x
    const down = event.clientY - from.y
    from = undefined
    if (Math.abs(across) > 40 && Math.abs(across) > 1.5 * Math.abs(down)) step(across < 0 ? 1 : -1)
  })
  target.addEventListener('pointercancel', () => (from = undefined))
}

function slider(id: string, apply: (fraction: number) => void): void {
  const input = element<HTMLInputElement>(id)
  const update = () => {
    apply(Number(input.value) / 100)
    element(`${id}Value`).textContent = `${input.value}%`
  }
  input.addEventListener('input', update)
  update()
}

start().catch((error: unknown) => {
  element('animationName').textContent = 'The simulator could not start'
  element('animationNote').textContent = error instanceof Error ? error.message : String(error)
  throw error
})
