import { defineConfig } from 'vite'

export default defineConfig({
  // Base path for GitHub Pages - uses repo name
  base: '/chromance-platformio/',
  build: {
    outDir: 'dist',
  },
})
