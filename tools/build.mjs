// Builds dist/index.html: one file with the WebAssembly module and host, opens with a double click.
import { execFileSync } from 'node:child_process'
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs'
import { dirname, join } from 'node:path'
import { fileURLToPath } from 'node:url'

const root = join(dirname(fileURLToPath(import.meta.url)), '..')
const read = (path) => readFileSync(join(root, path), 'utf8')
const wasmPath = join(root, 'dist', 'isoria.wasm')

mkdirSync(join(root, 'dist'), { recursive: true })
execFileSync(process.env.BLOOD ?? 'blood', ['build', 'isoria.web', '--target', 'wasm32-unknown-unknown', '--emit', 'cdylib', '--opt', '3', '-o', wasmPath], { cwd: root, stdio: 'inherit' })

const wasm = readFileSync(wasmPath)
const inline = (source) => source.replace(/^import .*\n/gm, '').replace(/^export \{.*\}\n/gm, '').replace(/^export /gm, '')
const script = [
  inline(read('web/bridge.js')),
  inline(read('web/host.js')),
  `const wasmText = '${wasm.toString('base64')}'`,
  'start(Uint8Array.from(atob(wasmText), (char) => char.charCodeAt(0)))',
].join('\n')

// A function as replacement keeps `$` in the code from being read as a pattern.
const page = read('web/index.html').replace('<!-- SCRIPT -->', () => `<script type="module">\n${script}\n</script>`)
writeFileSync(join(root, 'dist', 'index.html'), page)
console.log(`dist/index.html ${(page.length / 1024).toFixed(0)} KB, WebAssembly ${(wasm.length / 1024).toFixed(0)} KB`)
