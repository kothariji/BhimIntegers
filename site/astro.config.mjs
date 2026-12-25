import { defineConfig } from "astro/config";

// GitHub Pages, on its own subdomain: https://bhimintegers.kothariji.in/
export default defineConfig({
  site: "https://bhimintegers.kothariji.in",
  base: "/",
  trailingSlash: "ignore",
});
