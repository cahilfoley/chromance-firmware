import { Ear } from './ear'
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
  ['party', 'Party mode'],
  ['newYear', 'New Year'],
  ['australia', 'Australia Day'],
  ['halloween', 'Halloween'],
  ['christmas', 'Christmas'],
  ['everyday', 'Everyday'],
]

/** Midnight in Sydney, in seconds after midnight in Perth. */
const SYDNEY_MIDNIGHT = -3 * 3600

/** Places to start watching New Year's Eve before midnight, in seconds after midnight. */
const EVE_MOMENTS: [string, number][] = [
  ['Sydney: before it starts', SYDNEY_MIDNIGHT - 315],
  ['Sydney: last 15 seconds', SYDNEY_MIDNIGHT - 15],
  ['Just before it starts', -315],
  ['Filling up', -180],
  ['Last minute', -70],
  ['Last 15 seconds', -15],
]

function clockText(secondsAfterMidnight: number): string {
  const total = Math.floor(secondsAfterMidnight + 86400) % 86400
  const two = (value: number) => String(value).padStart(2, '0')
  const hour = Math.floor(total / 3600)
  return `${hour % 12 || 12}:${two(Math.floor(total / 60) % 60)}:${two(total % 60)} ${hour < 12 ? 'am' : 'pm'}`
}

/** When midnight strikes in midnight.mp3, in seconds. It has to match LEAD in make-music.py. */
const MUSIC_MIDNIGHT = 120

/** What to look for in the animations that are new. */
const NOTES: Record<string, string> = {
  campfire: 'Flames lick up from the bottom, and embers drift off.',
  aurora: 'Northern lights: slow curtains of green and violet. A calm one.',
  lavaLamp: 'Warm blobs rise, sink and melt into each other. A calm one.',
  wavePool: 'Water sloshes from side to side, with foam where it is rough. Now and then something falls in.',
  dotMuncher: 'The arcade game plays itself. After a big dot the ghosts turn blue and run.',
  soundRipples: 'The music spreads from the centre: bass red, voices green, high notes blue. Without music it makes up a beat.',
  rainbowSwirl: 'The whole rainbow, stirred. Twice as fast in party mode.',
  kaleidoscope: 'Petals of two colours open and close around the centre. Twice as fast in party mode.',
  doubleHelix: 'Two strands wind around each other. Twice as fast in party mode.',
  hexagonTunnel: 'Hexagons rush towards the centre, like flying down a tunnel. Much faster in party mode.',
  ringVolleys: 'Rings race out from two places at once.',
  cometChase: 'Comets chase each other around the edge while the spokes keep the beat.',
  poppingCubes: 'Two cubes light up on every beat.',
  colourSweeps: 'Broad bands of colour cross the wall, each from another side.',
  tumblingCubes: 'The three sides of every cube take turns, so the cubes seem to tumble.',
  neonPictures: 'A heart, a star, a glass and a butterfly.',
  climbingArrows: 'Arrowheads climb the wall.',
  equaliser: 'Seven columns jump to a beat.',
  searchlights: 'Three beams swing about from below.',
  cubesAndRings: 'Popping cubes with rings on top.',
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
  const partyButton = document.createElement('button')
  let party = false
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
    if (group === 'party') {
      partyButton.className = 'animation'
      partyButton.textContent = '▶ Play the party playlist'
      partyButton.addEventListener('click', playParty)
      grid.prepend(partyButton)
    }
    const section = document.createElement('section')
    section.className = 'group'
    section.dataset.group = group
    section.append(heading, grid)
    element('groups').append(section)
  }

  const eveButtons = new Map<number, HTMLButtonElement>()
  let eve = false
  const parts = wall.showParts.map(({ name, start }): [string, number] => [name, Math.round(start * 10) / 10])
  for (const [label, seconds] of [...EVE_MOMENTS, ...parts, ['What comes after', 175] as [string, number]]) {
    const button = document.createElement('button')
    button.className = 'animation'
    const time = document.createElement('small')
    time.textContent = clockText(seconds)
    button.append(time, label)
    button.addEventListener('click', () => playEve(seconds))
    element('eve').append(button)
    eveButtons.set(seconds, button)
  }

  let current = ordered[0]

  const music = new Audio('./midnight.mp3?v=3')
  music.preload = 'none'
  let musicChecked = 0

  /** Keep the music in step with the lights. */
  function followMusic(now: number): void {
    const time = eve ? timeOfShow() + MUSIC_MIDNIGHT : -1
    const wanted = element<HTMLInputElement>('sound').checked && time >= 0 && time < 303
    if (!wanted) {
      if (!music.paused) music.pause()
      return
    }
    if (now - musicChecked < 500) return
    musicChecked = now
    if (Math.abs(music.currentTime - time) > 0.12) music.currentTime = time
    // Browsers refuse until someone has clicked on the page.
    if (music.paused) music.play().catch(() => undefined)
  }

  const ear = new Ear(wall, element<HTMLAudioElement>('musicPlayer'))
  const musicButtons = ['musicDemo', 'musicFile', 'musicMicrophone'].map((id) => element<HTMLButtonElement>(id))
  const heardHint = element('musicHeard').textContent

  /** Start some music, or say why it won't. */
  async function dance(button: HTMLButtonElement, begin: () => Promise<void>): Promise<void> {
    if (eve) select(current) // the show has music of its own
    for (const other of musicButtons) other.classList.toggle('active', other === button)
    try {
      await begin()
      element('musicPlayer').hidden = ear.listening
    } catch (error) {
      stopDancing()
      element('musicHeard').textContent = `That didn't work: ${error instanceof Error ? error.message : String(error)}`
    }
  }
  function stopDancing(): void {
    ear.stop()
    element('musicPlayer').hidden = true
    for (const button of musicButtons) button.classList.remove('active')
    element('musicHeard').textContent = heardHint
  }
  function showTempo(): void {
    if (!musicButtons.some((button) => button.classList.contains('active'))) return
    const tempo = wall.heardTempo
    element('musicHeard').textContent = tempo > 0 ? `It hears ${Math.round(tempo)} beats a minute.` : 'Listening for a beat…'
  }
  // Skips the silent minute that the file begins with.
  musicButtons[0].addEventListener('click', () => dance(musicButtons[0], () => ear.play('./midnight.mp3?v=3#t=60')))
  musicButtons[1].addEventListener('click', () => element<HTMLInputElement>('musicPicker').click())
  element('musicPicker').addEventListener('change', () => {
    const picker = element<HTMLInputElement>('musicPicker')
    const file = picker.files?.[0]
    picker.value = ''
    if (file) void dance(musicButtons[1], () => ear.play(file))
  })
  musicButtons[2].addEventListener('click', () => {
    if (ear.listening) stopDancing()
    else void dance(musicButtons[2], () => ear.listen())
  })

  /** Seconds after midnight, here or in Sydney. */
  function timeOfShow(): number {
    return wall.eveTime < -3600 ? wall.eveTime - SYDNEY_MIDNIGHT : wall.eveTime
  }

  function select(animation: AnimationInfo): void {
    current = animation
    eve = party = false
    partyButton.classList.remove('active')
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
    url.searchParams.delete('party')
    window.history.replaceState({}, '', url)
  }

  function playEve(seconds: number): void {
    eve = true
    party = false
    stopDancing()
    wall.playEve(seconds)
    partyButton.classList.remove('active')
    clearSelection()
    for (const [other, button] of eveButtons) button.classList.toggle('active', other === seconds)

    const url = new URL(window.location.href)
    url.searchParams.set('eve', String(seconds))
    url.searchParams.delete('animation')
    url.searchParams.delete('party')
    window.history.replaceState({}, '', url)
  }

  function clearSelection(): void {
    for (const button of buttons.values()) {
      button.classList.remove('active')
      button.setAttribute('aria-pressed', 'false')
    }
  }

  function playParty(): void {
    party = true
    eve = false
    wall.playParty()
    clearSelection()
    for (const button of eveButtons.values()) button.classList.remove('active')
    partyButton.classList.add('active')

    const url = new URL(window.location.href)
    url.searchParams.set('party', 'on')
    url.searchParams.delete('animation')
    url.searchParams.delete('eve')
    window.history.replaceState({}, '', url)
  }

  function showPartyName(): void {
    const { name, key } = wall.shown
    if (element('animationName').textContent === name && element('animationNote').textContent?.startsWith('Party')) return
    element('animationName').textContent = name
    element('animationNote').textContent = `Party mode. ${NOTES[key] ?? ''}`
  }

  function showEveClock(): void {
    const clock = clockText(wall.eveTime)
    // While the show runs, say which part this is.
    const time = timeOfShow()
    const isShow = wall.shown.key === 'newYearCountdown' && time >= 0
    const part = isShow ? wall.showParts.filter(({ start }) => start <= time).at(-1) : undefined
    const note = `New Year's Eve: ${part?.name ?? wall.shown.name}`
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
  } else if (parameters.has('party')) {
    playParty()
  } else {
    select(ordered.find((animation) => animation.key === parameters.get('animation')) ?? current)
  }

  let lastFrame = performance.now()
  let framesSince = lastFrame
  let frames = 0

  function animate(now: number): void {
    // The first frame's time can be from just before the page was ready.
    renderer.render(wall.render(Math.max(0, now - lastFrame) / 1000))
    lastFrame = now
    if (eve) showEveClock()
    followMusic(now)
    if (party) showPartyName()

    frames++
    if (now - framesSince > 1000) {
      element('fps').textContent = `${frames} fps`
      frames = 0
      framesSince = now
      showTempo()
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
