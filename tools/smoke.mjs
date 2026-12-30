// Plays the built WebAssembly without a browser. Fails on a trap or a blank frame and prints frame times.
import { readFileSync } from 'node:fs'
import { performance } from 'node:perf_hooks'
import { loadGame, KEY_COUNT, WIDTH, HEIGHT } from '../web/bridge.js'

const frames = Number(process.argv[2] ?? 3600)
const game = await loadGame(readFileSync(new URL('../dist/isoria.wasm', import.meta.url)))
const keys = new Uint8Array(KEY_COUNT)
const ENTER = 40
const TAB = 43
const SKILLS = [30, 31, 32, 33, 20, 8, 21]
const MOVES = [26, 4, 22, 7]
const times = []

for (let frame = 0; frame < frames; frame += 1) {
  keys.fill(0)
  if (frame % 600 === 5) keys[ENTER] = 3
  if (frame % 90 === 40) keys[TAB] = 3
  if (frame % 20 === 10) keys[SKILLS[(frame / 20 | 0) % SKILLS.length]] = 3
  keys[MOVES[(frame / 50 | 0) % 4]] |= 1
  const began = performance.now()
  const pixels = game.frame([-1, -1, 0, 0, 0, 0, 0, 0, 1 / 60, 0, 0, 0, 0, 0], keys)
  times.push(performance.now() - began)
  if (pixels.length !== WIDTH * HEIGHT * 4) throw new Error(`Frame ${frame} has the wrong size`)
  if (frame % 200 === 0) {
    const colors = new Set()
    for (let at = 0; at < pixels.length; at += 4 * 997) colors.add(pixels[at] << 16 | pixels[at + 1] << 8 | pixels[at + 2])
    if (colors.size < 20) throw new Error(`Frame ${frame} looks blank`)
  }
}
times.sort((left, right) => left - right)
const share = (part) => times[Math.floor(times.length * part)].toFixed(2)
console.log(`${frames} frames ok, median ${share(0.5)} ms, 99 percent below ${share(0.99)} ms, budget 16.67 ms`)
