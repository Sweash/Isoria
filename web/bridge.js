// Connects to the WebAssembly module without any DOM, so Node can run it too.

export const WIDTH = 1280
export const HEIGHT = 800
// 512 SDL scancodes, then 21 controller buttons, as in platform.blood.
export const KEY_COUNT = 533
export const BUTTON_BASE = 512
const FRAME_BYTES = WIDTH * HEIGHT * 4
const SAMPLE_LENGTH = 14

function describeTrap(exports, error) {
  const address = exports.__blood_last_trap_ptr ? exports.__blood_last_trap_ptr() >>> 0 : 0
  if (!address) return error
  const view = new DataView(exports.memory.buffer, address, 16)
  const code = view.getUint32(0, true)
  if (!code) return error
  const start = view.getUint32(8, true)
  const length = view.getUint32(12, true)
  const place = length ? new TextDecoder().decode(new Uint8Array(exports.memory.buffer, start, length)) : `function ${start}`
  return new Error(`Blood trap ${code} in ${place}`)
}

export async function loadGame(wasmBytes) {
  const { instance } = await WebAssembly.instantiate(wasmBytes, {})
  const exports = instance.exports
  if (exports.__wasm_call_ctors) exports.__wasm_call_ctors()
  // A trap ends the instance. Name the cause instead of hiding it.
  const call = (name, ...values) => {
    try {
      return exports[name](...values)
    } catch (error) {
      throw describeTrap(exports, error)
    }
  }
  const reserve = (size) => call('blood_alloc', size, 16) >>> 0
  const sampleAt = reserve(SAMPLE_LENGTH * 8)
  const keysAt = reserve(KEY_COUNT)
  const frameAt = reserve(FRAME_BYTES)
  const textAt = reserve(256)
  const handle = call('isoria_new')

  return {
    // The view belongs to the module's memory and is only valid until the next call.
    frame: (sample, keys) => {
      new Float64Array(exports.memory.buffer, sampleAt, SAMPLE_LENGTH).set(sample)
      new Uint8Array(exports.memory.buffer, keysAt, KEY_COUNT).set(keys)
      call('isoria_frame', handle, sampleAt, SAMPLE_LENGTH, keysAt, KEY_COUNT, frameAt, FRAME_BYTES)
      return new Uint8ClampedArray(exports.memory.buffer, frameAt, FRAME_BYTES)
    },
    settings: () => {
      const length = call('isoria_settings', handle, textAt, 256) >>> 0
      return new TextDecoder().decode(new Uint8Array(exports.memory.buffer, textAt, length))
    },
    restore: (text) => {
      const bytes = new TextEncoder().encode(text).slice(0, 256)
      if (!bytes.length) return
      new Uint8Array(exports.memory.buffer, textAt, bytes.length).set(bytes)
      call('isoria_restore', handle, textAt, bytes.length)
    },
  }
}
