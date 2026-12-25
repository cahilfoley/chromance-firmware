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

/** What to look for in the animations that are new. */
const NOTES: Record<string, string> = {
  zip1Steady: 'One even speed the whole way, like water through pipes. No flash.',
  zip2Breathe: 'Slow and soft. Each move melts into the next.',
  zip3Snap: 'Over in a blink, then the cube holds still for a while.',
  zip4Bounce: 'The next cube springs open, falls back and settles, like a dropped ball.',
  zip5WindUp: 'Tension builds slowly, then it lets go and shoots off.',
  zip6Thread: 'No spark. The outline unwinds like a thread and winds around the next cube.',
  zip7Pour: 'No spark. All the light pours out of one cube and fills the next from the side.',
  zip8Stretch: 'Stretches like elastic until it holds both cubes, then the back lets go.',
  zip9Swarm: 'The cube breaks into seven sparks that find their own way and build the next one.',
  zip10Ripple: 'The cube bursts into a wave over the whole wall. The next cube stays lit in its wake.',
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

  let current = ordered[0]

  function select(animation: AnimationInfo): void {
    current = animation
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
    window.history.replaceState({}, '', url)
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

  const requested = new URLSearchParams(window.location.search).get('animation')
  select(ordered.find((animation) => animation.key === requested) ?? current)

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
