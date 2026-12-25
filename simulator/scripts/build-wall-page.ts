// Packs the drawing page into one compressed file, which goes into the firmware (see src/draw_server.cpp). The result is
// in git, so that building the firmware doesn't need Bun. Run this after changing the page or how drawings look.

import { mkdtempSync, rmSync } from 'node:fs'
import { tmpdir } from 'node:os'
import { join, resolve } from 'node:path'
import { build } from 'vite'

const simulator = resolve(import.meta.dir, '..')
const output = resolve(simulator, '../src/draw_page.html.gz')
const folder = mkdtempSync(join(tmpdir(), 'chromance-page-'))

try {
  await build({
    root: simulator,
    configFile: false, // that one builds the public site
    base: './',
    logLevel: 'warn',
    build: {
      target: 'es2022', // top-level await
      outDir: folder,
      emptyOutDir: true,
      modulePreload: false,
      rollupOptions: { input: join(simulator, 'draw.html') },
    },
  })

  const read = (path: string) => Bun.file(join(folder, path))
  let html = await read('draw.html').text()
  const [tag, scriptPath] = html.match(/<script type="module"[^>]*src="\.\/([^"]+)"[^>]*><\/script>/) ?? []
  if (!tag) throw new Error('The built page has no script')

  let script = await read(scriptPath).text()
  const wasm = [...new Bun.Glob('assets/*.wasm').scanSync(folder)]
  if (wasm.length !== 1) throw new Error('Expected exactly one WebAssembly file')
  const data = Buffer.from(await read(wasm[0]).arrayBuffer()).toString('base64')
  const reference = /""\+new URL\("[^"]+\.wasm",import\.meta\.url\)\.href/
  if (!reference.test(script)) throw new Error('The script does not load the WebAssembly file as expected')
  script = script.replace(reference, () => `"data:application/wasm;base64,${data}"`)

  html = html.replace(tag, '').replace('</body>', () => `<script type="module">${script.replaceAll('</script', '<\\/script')}</script></body>`)
  if (/(src|href)="\.?\//.test(html)) throw new Error('The page still needs another file')

  const packed = Bun.gzipSync(Buffer.from(html), { level: 9 })
  await Bun.write(output, packed)
  console.log(`Built ${output} (${(packed.length / 1024).toFixed(0)} KB)`)
} finally {
  rmSync(folder, { recursive: true })
}
