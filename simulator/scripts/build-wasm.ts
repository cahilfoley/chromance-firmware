// Compiles the firmware's animation core to WebAssembly.
//
// Needs a Zig toolchain, which is a self-contained clang. Uses `zig` if it is on the PATH, otherwise fetches a pinned
// copy through uv (https://docs.astral.sh/uv/).

import { mkdirSync } from 'node:fs'
import { join, resolve } from 'node:path'

const ZIG_VERSION = '0.14.1'

const simulator = resolve(import.meta.dir, '..')
const core = resolve(simulator, '../lib/ChromanceCore/src')
const output = join(simulator, 'src/generated/chromance.wasm')

function findZig(): string[] {
  if (Bun.which('zig')) return ['zig']
  if (Bun.which('uvx')) return ['uvx', '--from', `ziglang==${ZIG_VERSION}`, 'python', '-m', 'ziglang']
  console.error('Building the simulator needs either zig or uv. Install uv from https://docs.astral.sh/uv/')
  process.exit(1)
}

const sources = [...new Bun.Glob('**/*.cpp').scanSync({ cwd: core, absolute: true })].sort()
mkdirSync(join(simulator, 'src/generated'), { recursive: true })

const result = Bun.spawnSync(
  [
    ...findZig(),
    'c++',
    '--target=wasm32-wasi',
    '-mexec-model=reactor',
    '-std=c++17',
    '-O2',
    '-fno-exceptions',
    '-Wall',
    '-Wextra',
    '-Wl,--strip-all',
    `-I${core}`,
    join(simulator, 'wasm/bindings.cpp'),
    ...sources,
    '-o',
    output,
  ],
  { stdout: 'inherit', stderr: 'inherit' },
)
if (result.exitCode !== 0) process.exit(result.exitCode ?? 1)
console.log(`Built ${output} (${(Bun.file(output).size / 1024).toFixed(0)} KB)`)
