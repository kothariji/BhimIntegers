// Serve the current BhimInteger.h from the docs site so "Download" is same-origin.
import { copyFileSync } from "node:fs";
copyFileSync(new URL("../../BhimInteger.h", import.meta.url), new URL("../public/BhimInteger.h", import.meta.url));
