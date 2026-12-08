"""Genera simulador.html a partir de NavidadSonido.ino.

Lee las notas, duraciones, canciones y el tempo directamente del sketch,
para que el simulador suene exactamente igual que el ESP32.
Uso:  python herramientas/generar_simulador.py
"""
import json
import re
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
INO = RAIZ / "NavidadSonido" / "NavidadSonido.ino"
SALIDA = RAIZ / "simulador.html"

src = INO.read_text(encoding="utf-8")

defines = {m[0]: int(m[1]) for m in re.findall(r"#define\s+(\w+)\s+(\d+)", src)}
tempo = int(re.search(r"TEMPO_MS_SEMICORCHEA\s*=\s*(\d+)", src)[1])
pausa = int(re.search(r"PAUSA_ENTRE_CANCIONES\s*=\s*(\d+)", src)[1])


def valor(expr):
    total = 1
    for parte in expr.split("*"):
        parte = parte.strip()
        total *= int(parte) if parte.isdigit() else defines[parte]
    return total


arreglos = {}
for nombre, cuerpo in re.findall(r"const Nota (\w+)\[\]\s*=\s*\{(.*?)\n\};", src, re.S):
    cuerpo = re.sub(r"//.*", "", cuerpo)
    arreglos[nombre] = [[valor(f), valor(d)] for f, d in re.findall(r"\{\s*([\w*]+)\s*,\s*([\w*]+)\s*\}", cuerpo)]

canciones = [
    {"nombre": n, "notas": arreglos[a], "reps": int(r)}
    for n, a, r in re.findall(r'CANCION\("([^"]+)",\s*(\w+),\s*(\d+)\)', src)
]

datos = json.dumps({"tempo": tempo, "pausa": pausa, "canciones": canciones}, ensure_ascii=False)

HTML = """<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="utf-8">
<title>Simulador Navidad Sonido</title>
<style>
  body { font-family: system-ui, sans-serif; background:#0f1d14; color:#f3efe2; margin:0;
         display:flex; justify-content:center; padding:32px 16px; }
  main { max-width:520px; width:100%; }
  h1 { font-size:1.6rem; margin:0 0 4px; }
  p.sub { margin:0 0 24px; color:#b9c7bc; }
  .leds { display:flex; gap:24px; justify-content:center; margin:24px 0; }
  .led { width:56px; height:56px; border-radius:50%; background:#2a2a2a; transition:background .05s, box-shadow .05s; }
  .led.a.on { background:#ff3b3b; box-shadow:0 0 28px #ff3b3b; }
  .led.b.on { background:#3bff6a; box-shadow:0 0 28px #3bff6a; }
  .ahora { text-align:center; font-size:1.1rem; min-height:1.5em; }
  .controles { display:flex; gap:12px; justify-content:center; margin:20px 0; flex-wrap:wrap; }
  button { font:inherit; padding:10px 18px; border-radius:10px; border:1px solid #4d6b55;
           background:#1d3324; color:inherit; cursor:pointer; }
  button:hover { background:#27442f; }
  button.principal { background:#c8312b; border-color:#c8312b; }
  ul { list-style:none; padding:0; }
  li button { width:100%; text-align:left; margin:4px 0; }
  li button.activa { border-color:#f3c64a; }
  label { display:block; margin:16px 0 4px; color:#b9c7bc; }
  input[type=range] { width:100%; }
</style>
</head>
<body>
<main>
  <h1>Navidad Sonido &mdash; simulador</h1>
  <p class="sub">Suena con una onda cuadrada, como el buzzer del ESP32. Las notas y el tempo se leen de NavidadSonido.ino.</p>

  <div class="leds"><div class="led a" id="ledA"></div><div class="led b" id="ledB"></div></div>
  <div class="ahora" id="ahora">Detenido</div>

  <div class="controles">
    <button class="principal" id="play">&#9654; Reproducir</button>
    <button id="siguiente">&#9197; Siguiente (botón BOOT)</button>
    <button id="stop">&#9632; Detener</button>
  </div>

  <label for="vol">Volumen</label>
  <input type="range" id="vol" min="0" max="0.3" step="0.01" value="0.08">
  <label for="tempo">Tempo: <span id="tempoTxt"></span> ms por semicorchea (en el sketch: TEMPO_MS_SEMICORCHEA)</label>
  <input type="range" id="tempo" min="60" max="200" step="5">

  <ul id="lista"></ul>
</main>
<script>
const DATOS = __DATOS__;
let ctx = null, ganancia = null, osc = null;
let actual = 0, sesion = 0, ledToggle = false;
let tempo = DATOS.tempo;
const $ = id => document.getElementById(id);

function asegurarAudio() {
  if (ctx) return;
  ctx = new AudioContext();
  ganancia = ctx.createGain();
  ganancia.gain.value = parseFloat($("vol").value);
  ganancia.connect(ctx.destination);
}
function sonar(freq) {
  callar();
  osc = ctx.createOscillator();
  osc.type = "square";
  osc.frequency.value = freq;
  osc.connect(ganancia);
  osc.start();
}
function callar() { if (osc) { osc.stop(); osc.disconnect(); osc = null; } }
function leds(on) {
  $("ledA").classList.toggle("on", on && ledToggle);
  $("ledB").classList.toggle("on", on && !ledToggle);
}
const esperar = ms => new Promise(r => setTimeout(r, ms));

function marcar() {
  document.querySelectorAll("#lista button").forEach((b, i) => b.classList.toggle("activa", i === actual));
}

async function tocarDesde(indice) {
  asegurarAudio();
  await ctx.resume();
  const mia = ++sesion;
  actual = indice;
  while (mia === sesion) {
    const c = DATOS.canciones[actual];
    $("ahora").textContent = "Tocando: " + c.nombre;
    marcar();
    for (let r = 0; r < c.reps; r++) {
    $("ahora").textContent = "Tocando: " + c.nombre + (c.reps > 1 ? " (vuelta " + (r + 1) + " de " + c.reps + ")" : "");
    if (r > 0) await esperar(tempo * 8);
    for (const [freq, dur] of c.notas) {
      if (mia !== sesion) return;
      const total = dur * tempo, sonido = Math.floor(total * 85 / 100);
      if (freq === 0) { callar(); leds(false); await esperar(total); continue; }
      ledToggle = !ledToggle; leds(true); sonar(freq);
      await esperar(sonido);
      if (mia !== sesion) return;
      callar();
      await esperar(total - sonido);
    }
    }
    callar(); leds(false);
    if (mia !== sesion) return;
    actual = (actual + 1) % DATOS.canciones.length;
    await esperar(DATOS.pausa);
  }
}
function detener() { sesion++; callar(); leds(false); $("ahora").textContent = "Detenido"; }

$("play").onclick = () => tocarDesde(actual);
$("stop").onclick = detener;
$("siguiente").onclick = () => tocarDesde((actual + 1) % DATOS.canciones.length);
$("vol").oninput = e => { if (ganancia) ganancia.gain.value = parseFloat(e.target.value); };
$("tempo").value = tempo; $("tempoTxt").textContent = tempo;
$("tempo").oninput = e => { tempo = parseInt(e.target.value); $("tempoTxt").textContent = tempo; };

DATOS.canciones.forEach((c, i) => {
  const li = document.createElement("li"), b = document.createElement("button");
  b.textContent = (i + 1) + ". " + c.nombre;
  b.onclick = () => tocarDesde(i);
  li.appendChild(b); $("lista").appendChild(li);
});
marcar();
</script>
</body>
</html>
"""

SALIDA.write_text(HTML.replace("__DATOS__", datos), encoding="utf-8")
def segundos(c):
    return (sum(d for _, d in c["notas"]) * tempo * c["reps"] + (c["reps"] - 1) * 8 * tempo) / 1000


print(f"Generado {SALIDA} con {len(canciones)} canciones:")
for c in canciones:
    print(f"  {c['nombre']}: {len(c['notas'])} notas x{c['reps']} = {segundos(c):.0f} s")
