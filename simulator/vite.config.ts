import { defineConfig } from 'vite'

export default defineConfig({
  // Use relative paths for assets - works with any deployment path
  base: './',
  build: {
    outDir: 'dist',
    target: 'es2022', // top-level await
    rollupOptions: { input: ['index.html', 'draw.html'] },
  },
})
