// Browser host: collects input, shows the finished picture and stores the controls. No game rules.
import { loadGame, WIDTH, HEIGHT, KEY_COUNT, BUTTON_BASE } from './bridge.js'

const SAVE_KEY = 'isoria-controls'
const FRAME_MS = 1000 / 60
const DOWN = 1
const PRESSED = 2
const RELEASED = 4

// KeyboardEvent.code to SDL scancode, so both versions share key names and saved bindings.
const SCANCODES = {
  Enter: 40, Escape: 41, Backspace: 42, Tab: 43, Space: 44, Minus: 45, Equal: 46, BracketLeft: 47, BracketRight: 48,
  Backslash: 49, Semicolon: 51, Quote: 52, Backquote: 53, Comma: 54, Period: 55, Slash: 56, CapsLock: 57,
  Insert: 73, Home: 74, PageUp: 75, Delete: 76, End: 77, PageDown: 78, ArrowRight: 79, ArrowLeft: 80, ArrowDown: 81, ArrowUp: 82,
  Numpad0: 98, NumpadEnter: 40, ControlLeft: 224, ShiftLeft: 225, AltLeft: 226, ControlRight: 228, ShiftRight: 229, AltRight: 230,
}
for (let index = 0; index < 26; index += 1) SCANCODES[`Key${String.fromCharCode(65 + index)}`] = 4 + index
for (let digit = 1; digit <= 9; digit += 1) {
  SCANCODES[`Digit${digit}`] = 29 + digit
  SCANCODES[`Numpad${digit}`] = 88 + digit
}
SCANCODES.Digit0 = 39

// Standard gamepad layout to SDL controller buttons.
const PAD_BUTTONS = { 0: 0, 1: 1, 2: 2, 3: 3, 4: 9, 5: 10, 8: 4, 9: 6, 10: 7, 11: 8, 12: 11, 13: 12, 14: 13, 15: 14 }
const LEFT_TRIGGER = 6

const canvas = document.querySelector('canvas')
const context = canvas.getContext('2d', { alpha: false })
const keys = new Uint8Array(KEY_COUNT)
const mouse = { x: -1, y: -1, moveX: 0, moveY: 0, click: null, drag: 0 }
let lostFocus = false

function setKey(code, active) {
  if (active && !(keys[code] & DOWN)) keys[code] |= DOWN | PRESSED
  if (!active && keys[code] & DOWN) keys[code] = (keys[code] & PRESSED) | RELEASED
}

function resize() {
  const scale = Math.min(window.innerWidth / WIDTH, window.innerHeight / HEIGHT)
  canvas.style.width = `${WIDTH * scale}px`
  canvas.style.height = `${HEIGHT * scale}px`
}

function track(event) {
  const area = canvas.getBoundingClientRect()
  const nextX = Math.floor(((event.clientX - area.left) / area.width) * WIDTH)
  const nextY = Math.floor(((event.clientY - area.top) / area.height) * HEIGHT)
  if (mouse.drag) {
    mouse.moveX += nextX - mouse.x
    mouse.moveY += nextY - mouse.y
  }
  mouse.x = nextX
  mouse.y = nextY
}

function listen() {
  window.addEventListener('resize', resize)
  window.addEventListener('blur', () => {
    lostFocus = true
    mouse.drag = 0
    keys.fill(0)
  })
  window.addEventListener('keydown', (event) => {
    const code = SCANCODES[event.code]
    if (code === undefined || event.metaKey) return
    event.preventDefault()
    if (!event.repeat) setKey(code, true)
  })
  window.addEventListener('keyup', (event) => {
    const code = SCANCODES[event.code]
    if (code !== undefined) setKey(code, false)
  })
  canvas.addEventListener('pointermove', track)
  canvas.addEventListener('pointerdown', (event) => {
    track(event)
    canvas.setPointerCapture(event.pointerId)
    if (event.button === 0) mouse.click = { x: mouse.x, y: mouse.y }
    else mouse.drag |= 1 << event.button
  })
  canvas.addEventListener('pointerup', (event) => {
    mouse.drag &= ~(1 << event.button)
  })
  canvas.addEventListener('contextmenu', (event) => event.preventDefault())
}

function readGamepad() {
  const pad = Array.from(navigator.getGamepads?.() ?? []).find((entry) => entry?.connected)
  for (const [from, target] of Object.entries(PAD_BUTTONS)) setKey(BUTTON_BASE + target, Boolean(pad?.buttons[from]?.pressed))
  if (!pad) return [0, 0, 0, 0, 0, 0]
  return [1, pad.axes[0], pad.axes[1], pad.axes[2] ?? 0, pad.axes[3] ?? 0, pad.buttons[LEFT_TRIGGER]?.value ?? 0]
}

function store(text) {
  try {
    localStorage.setItem(SAVE_KEY, text)
  } catch {
    // Private windows may refuse storage. The controls then last for this session.
  }
}

function stored() {
  try {
    return localStorage.getItem(SAVE_KEY) ?? ''
  } catch {
    return ''
  }
}

async function start(wasmBytes) {
  try {
    const game = await loadGame(wasmBytes)
    game.restore(stored())
    listen()
    resize()
    canvas.focus()
    let last = performance.now()
    const tick = (now) => {
      try {
        // Faster displays would only redraw the same 60 Hz simulation.
        if (now - last >= FRAME_MS - 2) {
          const seconds = (now - last) / 1000
          last = now
          const [controller, ...sticks] = readGamepad()
          const point = mouse.click ?? mouse
          const pixels = game.frame([point.x, point.y, mouse.moveX, mouse.moveY, mouse.click ? 1 : 0, mouse.drag ? 1 : 0, lostFocus ? 1 : 0, controller, seconds, ...sticks], keys)
          context.putImageData(new ImageData(pixels, WIDTH, HEIGHT), 0, 0)
          for (let index = 0; index < KEY_COUNT; index += 1) keys[index] &= DOWN
          mouse.click = null
          mouse.moveX = 0
          mouse.moveY = 0
          lostFocus = false
          const changed = game.settings()
          if (changed) store(changed)
        }
        requestAnimationFrame(tick)
      } catch (error) {
        fail(error)
      }
    }
    requestAnimationFrame(tick)
  } catch (error) {
    fail(error)
  }
}

function fail(error) {
  const box = document.querySelector('#error')
  box.textContent = `Isoria stopped: ${error.message}. Reload the page to start again.`
  box.hidden = false
  console.error(error)
}

export { start }
