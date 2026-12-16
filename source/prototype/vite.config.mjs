import { defineConfig } from 'vite'
import react from '@vitejs/plugin-react'
export default defineConfig({
  build:{outDir: 'dist/client', assetsInlineLimit:8000000, modulePreload:false},
  plugins:[react()]
})
