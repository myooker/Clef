import { defineConfig } from "vite";
import react from "@vitejs/plugin-react";
import path from "node:path";

// The backend (Crow) runs on :18080 in dev. In production nginx serves the
// built /dist and proxies /api and /auth to keep requests same-origin.
// Override the dev proxy target with VITE_API_TARGET if your backend is elsewhere
// (e.g. the dockerized stack on http://localhost:8080).
const API_TARGET = process.env.VITE_API_TARGET ?? "http://localhost:18080";
const proxy = {
  "/api": { target: API_TARGET, changeOrigin: true },
  "/auth/": { target: API_TARGET, changeOrigin: true },
};

export default defineConfig({
  plugins: [react()],
  resolve: {
    alias: {
      "@": path.resolve(__dirname, "./src"),
    },
  },
  server: {
    port: 5173,
    proxy,
  },
  preview: {
    port: 4173,
    proxy,
  },
});
