// Small progressive enhancements: the live worked sum, copy buttons, and the
// current-section marker. The page reads fine without any of it.

const LIMB = 1_000_000_000n;
const VALID = /^[+-]?\d+$/; // exactly what BhimInteger accepts

type Op = "+" | "-" | "*";

function toLimbs(v: bigint): string[] {
  let m = v < 0n ? -v : v;
  if (m === 0n) return ["0"];
  const out: string[] = [];
  while (m > 0n) {
    out.unshift((m % LIMB).toString());
    m /= LIMB;
  }
  return out.map((s, i) => (i === 0 ? s : s.padStart(9, "0")));
}

function signed(v: bigint, limbs: string[]): string[] {
  if (v >= 0n) return limbs;
  const copy = limbs.slice();
  copy[0] = "\u2212" + copy[0];
  return copy;
}

function setupWorkedSum() {
  const a = document.getElementById("wa") as HTMLInputElement | null;
  const b = document.getElementById("wb") as HTMLInputElement | null;
  const sum = document.getElementById("sum");
  const note = document.getElementById("worked-note");
  const cpp = document.getElementById("worked-cpp");
  const opButtons = Array.from(document.querySelectorAll<HTMLButtonElement>(".ops [data-op]"));
  if (!a || !b || !sum || !note || !cpp) return;
  let op: Op = "+";

  const cell = (text: string, cls = "") => {
    const s = document.createElement("span");
    s.textContent = text;
    if (cls) s.className = cls;
    return s;
  };
  const row = (cls: string, cells: HTMLElement[]) => {
    const r = document.createElement("div");
    r.className = "row " + cls;
    cells.forEach((c) => r.appendChild(c));
    return r;
  };

  const render = (animate: boolean) => {
    const as = a.value, bs = b.value;
    const okA = VALID.test(as), okB = VALID.test(bs);
    a.setAttribute("aria-invalid", String(!okA));
    b.setAttribute("aria-invalid", String(!okB));
    sum.replaceChildren();
    if (!okA || !okB) {
      const bad = !okA ? as : bs;
      const p = document.createElement("p");
      p.className = "error";
      p.textContent = bad === ""
        ? "Write a number on both lines."
        : `"${bad.slice(0, 24)}" isn't an integer. BhimInteger would throw std::invalid_argument.`;
      sum.appendChild(p);
      note.textContent = "Digits only, with one optional + or − in front.";
      cpp.textContent = `BhimInteger("${bad.slice(0, 24)}")  // throws`;
      return;
    }
    const x = BigInt(as), y = BigInt(bs);
    const r = op === "+" ? x + y : op === "-" ? x - y : x * y;
    const lx = toLimbs(x), ly = toLimbs(y), lr = toLimbs(r);
    const n = Math.max(lx.length, ly.length, lr.length);
    const pad = (arr: string[]) => Array(n - arr.length).fill("").concat(arr);

    // Carries only make sense for a plain sum of same-signed numbers.
    const carries: string[] = Array(n).fill("");
    if (op === "+" && (x < 0n) === (y < 0n)) {
      const ax = x < 0n ? -x : x, ay = y < 0n ? -y : y;
      let cx = ax, cy = ay, carry = 0n;
      for (let i = n - 1; i >= 0; i--) {
        const s = (cx % LIMB) + (cy % LIMB) + carry;
        carry = s >= LIMB ? 1n : 0n;
        cx /= LIMB; cy /= LIMB;
        if (carry && i > 0) carries[i - 1] = "1";
      }
    }

    const opGlyph = op === "+" ? "+" : op === "-" ? "\u2212" : "\u00d7";
    sum.appendChild(row("carries", [cell(""), ...carries.map((c) => cell(c, c ? "c" : ""))]));
    sum.appendChild(row("", [cell(""), ...pad(signed(x, lx)).map((t) => cell(t))]));
    sum.appendChild(row("", [cell(opGlyph, "op"), ...pad(signed(y, ly)).map((t) => cell(t))]));
    const rule = document.createElement("div");
    rule.className = "rule";
    sum.appendChild(rule);
    const totalCells = [cell(""), ...pad(signed(r, lr)).map((t) => cell(t))];
    if (animate) totalCells.forEach((c) => c.classList.add("ink-in"));
    sum.appendChild(row("total", totalCells));
    sum.style.setProperty("--n", String(n));
    // Shrink the handwriting until the whole sum fits; past a floor, let it scroll.
    sum.style.fontSize = "";
    const fit = sum.parentElement!.clientWidth / sum.scrollWidth;
    if (fit < 1) {
      const px = parseFloat(getComputedStyle(sum).fontSize);
      sum.style.fontSize = `${Math.max(14, Math.floor(px * fit * 0.98))}px`;
    }
    sum.scrollLeft = sum.scrollWidth; // like on paper, start from the units end

    note.textContent =
      op === "+" ? "Carried like on paper, nine digits at a time. That's how BhimInteger stores every number."
      : op === "-" ? "Borrows work the same way, one nine-digit limb at a time."
      : `${lr.length} limb${lr.length === 1 ? "" : "s"}. Above 40 limbs (360 digits), BhimInteger switches to Karatsuba.`;
    const lit = (s: string) => (s.length <= 18 && Math.abs(Number(s)) < 2 ** 53 ? s : `BhimInteger("${s}")`);
    cpp.textContent = `BhimInteger("${as}") ${op} ${lit(bs)}`;
  };

  for (const btn of opButtons) {
    btn.addEventListener("click", () => {
      op = btn.dataset.op as Op;
      opButtons.forEach((o) => o.setAttribute("aria-checked", String(o === btn)));
      render(true);
    });
  }
  // Arrow keys move between the radio-style operation buttons.
  document.querySelector(".ops")?.addEventListener("keydown", (e) => {
    const ke = e as KeyboardEvent;
    if (ke.key !== "ArrowRight" && ke.key !== "ArrowLeft") return;
    const i = opButtons.findIndex((o) => o.getAttribute("aria-checked") === "true");
    const next = opButtons[(i + (ke.key === "ArrowRight" ? 1 : opButtons.length - 1)) % opButtons.length];
    next.focus();
    next.click();
  });
  // ?a=…&b=…&op=mul prefills the sum, so a worked example can be shared as a link.
  const params = new URLSearchParams(location.search);
  if (params.has("a")) a.value = params.get("a")!.slice(0, 90);
  if (params.has("b")) b.value = params.get("b")!.slice(0, 90);
  const opParam = ({ add: "+", sub: "-", mul: "*" } as Record<string, Op>)[params.get("op") ?? ""];
  if (opParam) {
    op = opParam;
    opButtons.forEach((o) => o.setAttribute("aria-checked", String(o.dataset.op === op)));
  }
  for (const input of [a, b]) {
    input.maxLength = 90;
    input.addEventListener("input", () => render(true));
  }
  render(false);
  // Show the units end of a long default value, as the sum below does.
  for (const input of [a, b]) {
    input.scrollLeft = input.scrollWidth;
    input.addEventListener("blur", () => (input.scrollLeft = input.scrollWidth));
  }
  let resizeQueued = false;
  window.addEventListener("resize", () => {
    if (resizeQueued) return;
    resizeQueued = true;
    requestAnimationFrame(() => { resizeQueued = false; render(false); });
  });
}

async function copyText(text: string): Promise<boolean> {
  try {
    await navigator.clipboard.writeText(text);
    return true;
  } catch {
    return false;
  }
}

function setupCopy() {
  const line = document.querySelector<HTMLButtonElement>(".copy-line");
  if (line) {
    const state = line.querySelector(".copy-state");
    line.addEventListener("click", async () => {
      const ok = await copyText(line.dataset.copy ?? "");
      if (!state) return;
      state.textContent = ok ? "Copied" : "Select it";
      line.classList.toggle("copied", ok);
      setTimeout(() => { state.textContent = "Copy"; line.classList.remove("copied"); }, 1600);
    });
  }
  for (const pre of document.querySelectorAll<HTMLPreElement>(".doc pre.astro-code")) {
    const wrap = document.createElement("div");
    wrap.className = "code-wrap";
    pre.replaceWith(wrap);
    wrap.appendChild(pre);
    const btn = document.createElement("button");
    btn.type = "button";
    btn.className = "code-copy";
    btn.textContent = "Copy";
    btn.setAttribute("aria-label", "Copy this code");
    btn.addEventListener("click", async () => {
      const ok = await copyText(pre.innerText);
      btn.textContent = ok ? "Copied" : "Couldn't copy";
      setTimeout(() => (btn.textContent = "Copy"), 1600);
    });
    wrap.appendChild(btn);
  }
}

function setupContents() {
  const links = new Map<string, HTMLAnchorElement>();
  document.querySelectorAll<HTMLAnchorElement>(".contents a[data-section]").forEach((a) => links.set(a.dataset.section!, a));
  const mark = (id: string) => links.forEach((a, key) => a.setAttribute("aria-current", String(key === id)));
  const sections = Array.from(document.querySelectorAll<HTMLElement>(".doc section[id]"));
  const update = () => {
    const y = window.innerHeight * 0.3;
    let current = sections[0]?.id;
    for (const s of sections) if (s.getBoundingClientRect().top <= y) current = s.id;
    if (current) mark(current);
  };
  let queued = false;
  window.addEventListener("scroll", () => {
    if (queued) return;
    queued = true;
    requestAnimationFrame(() => { queued = false; update(); });
  }, { passive: true });
  update();

  // On phones the contents start folded and close after a pick.
  const details = document.querySelector<HTMLDetailsElement>(".contents");
  const phone = window.matchMedia("(max-width: 860px)");
  if (details) {
    const sync = () => { details.open = !phone.matches; };
    sync();
    phone.addEventListener("change", sync);
    details.addEventListener("click", (e) => {
      if (phone.matches && (e.target as HTMLElement).closest("a")) details.open = false;
    });
    details.querySelector("summary")?.addEventListener("click", (e) => { if (!phone.matches) e.preventDefault(); });
  }
}

setupWorkedSum();
setupCopy();
setupContents();
