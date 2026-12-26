# Supernova II Pro-X — Virtual Analog VST3 / AU / Standalone Synthesizer

![Supernova II Pro-X Front Panel](docs/screenshot.png)

Clon de sintetizador **Novation Supernova II Rack PRO-X (48 Voces)** en formato **VST3 / AU / Standalone** (C++20 + JUCE 8), con interfaz fotorrealista basada en el rack hardware original, **64 presets icónicos de Trance y Tech Trance**, e **importación/exportación SysEx (`.syx` y `.mid`) compatible con el hardware original**.

---

## Características Principales

### Motor de Síntesis ASM (Analogue Sound Modelling) — 48 Voces PRO-X
- **3 Osciladores PolyBLEP por voz**: `Square` (PWM), `Sawtooth`, **`Double Saw`** (con modulación de fase estéreo auténtica de Supernova II), `Audio In 1/2`, control `Hardness / Soften`, **Hard Sync**, **Ring Modulator (`1*3`, `2*3`)**, **FM audio-rate (`1*3`, `2*3`, `Noise`)**, generador de ruido suavizado y `VCO Drift`.
- **Unison Estéreo (2 a 8 voces)** con detune y panorama abierto para supersaws masivos de Trance.
- **Filtro Multimodo ZDF/TPT**: pendientes **12 dB / 18 dB (Acid) / 24 dB**, modos `Low`, `Band`, `High`, `Res LPF/BPF/HPF`, `Notch` y filtros duales **Special** (`LPF+LPF`, `BPF+BPF`, `HPF+HPF`, `LPF+BPF`, `BPF+HPF`) con `Special Width`, **`Overdrive`** pre-filtro y **`Q-Norm`** (conserva los graves con alta resonancia).
- **3 Envolventes ADSR Exponenciales** (`Env 1 Amp`, `Env 2`, `Env 3`) con Delay, Velocity, Key Tracking, AD Repeat y Multi/Single Trigger.
- **2 LFOs** (`Square`, `Saw`, `Triangle`, `S/H`) con Tempo Sync, Delay Fade/Gate y Slew/Soften.
- **Matriz de Modulación completa** de Osciladores y Filtro (`LFO 1`, `LFO 2`, `Env 2`, `Env 3`, `Wheel` → `Mix`, `Pitch`, `Width`, `Sync`, `Hardness`, `Freq`, `Reso`).
- **Arpegiador Trance/Tech Trance** sincronizado al BPM del DAW, con Latch, Keysync, Gate Time, 1–4 octavas y 8 patrones rítmicos.
- **7 Efectos Simultáneos + Vocoder Formant**:
  1. `Distortion` (saturación asimétrica cálida / crunch)
  2. `EQ Bass/Treble` + `Comb Filter` modulado
  3. `Autopan / Tremolo`
  4. `Quad Chorus / Flanger / Phaser de 6 etapas`
  5. `Stereo Ping-Pong Delay` sincronizado al BPM (con ratios `1:0.75`, HF Damp y Width)
  6. `Reverb Estéreo` (16 modos: Gated Reverse/Gentle, Chambers, Rooms, Large Plates & Halls)
  7. `Vocoder` (banco de formantes controlado por `Balance`)

### Compatibilidad SysEx Hardware Original (`.syx` y `.mid`)
- **Importa** dumps individuales y bancos completos de **Novation Supernova II Rack (`0x24`), Supernova II Keyboard (`0x22`), Nova II (`0x23`), Nova (`0x21`) y Supernova I (`0x20`)**, tanto archivos `.syx` crudos como archivos MIDI estándar `.mid` (SMF) y SysEx en tiempo real por MIDI IN.
- **Exporta** el sonido actual (`394 bytes`: `ProgMain 0x00` de 296B + `ProgExt 0x1E` de 88B) o el banco completo en formato `.syx` listo para enviarse al sintetizador hardware original.
- Incluye el banco de fábrica ya exportado en [`Presets/SupernovaII_Trance_TechTrance_Bank.syx`](Presets/SupernovaII_Trance_TechTrance_Bank.syx).

### 64 Presets Incluidos (Trance & Tech Trance)
- **Banco A — Classic & Euphoric Trance (001–032)**: `Trans Euro Exprs`, `Ferry System F`, `Adagio Strings`, `Rank1 Airwave`, `Binary Finary 99`, `PvD For An Angel`, `Tiesto Suburbia`, `Gouryella Dream`, `Armin Comm Pad`, `Push Universal`, `Sasha Xpander`, `Chicane Saltwtr`, `Veracocha Carte`, `Delerium Silence`, `ATB Pitch Pluck`, `Cosmic Gate Lead`, `Solarstone Arp`, `A&B Ocean Pluck`, `BT Flaming June`, `Paul Oakenfold`, `Nu NRG Dreamland`, `Super8 Euphoria`, `Thrillseekers`, `Ferry Moonman`, `Energy 52 Cafe`, `Gated Trance Pad`, `Euphoric PianoLd`, `Ibiza Dawn Pad`, `Rolling 16th Bs`, `Offbeat Sub Bass`, `Trance Uplifter`, `Nova Choir Pad`.
- **Banco B — Tech Trance, Hard Trance & Acid (033–064)**: `Marco V Simulated`, `Mauro Picotto`, `Sander vD Riff`, `Bryan Kearney`, `Marcel Woods`, `303 Acid Squelch`, `303 Distorted`, `Tech Hoover`, `Rave Horn Stab`, `Hard Sync Lead`, `FM Metallic Stab`, `Tech Roller Bass`, `Reese Dark Bass`, `Acid Arp 140`, `Psybass Triplet`, `RingMod Scream`, `Comb Screamer`, `Gated Acid Seq`, `Hard Trance Saw`, `Sub Kick Bass`, `Dark Tech Pluck`, `Siren FX Riser`, `Noise Sweeper`, `Electro Tech Bs`, `Bleep Tech Seq`, `Warehouse Chord`, `Laser Zap FX`, `Distorted Arp`, `Dark Drone Pad`, `Vortex Downlift`, `Trance SnareRoll`, `Init Program`.

---

## Descarga e Instalación (Windows / macOS / Linux)

1. Ve a la pestaña **Actions** o **Releases** de este repositorio y descarga el paquete para tu sistema operativo (por ejemplo `SupernovaII-ProX-Windows-x64.zip`).
2. **Windows (VST3)**: Copia `Supernova II Pro-X.vst3` en:
   ```
   C:\Program Files\Common Files\VST3\
   ```
   También incluye `Supernova II Pro-X.exe` (versión Standalone).
3. **macOS**: Copia `.vst3` en `~/Library/Audio/Plug-Ins/VST3/` y `.component` (AU) en `~/Library/Audio/Plug-Ins/Components/`.
4. **Linux**: Copia `.vst3` en `~/.vst3/`.

### Atajos en la Interfaz Hardware
- **Click en la pantalla LCD o botón `find`**: Abre el navegador de los 64 presets + importación/exportación SysEx.
- **Botón `global`**: Importar/exportar `.syx`/`.mid` y reproducir el **Demo Riff Trance (138 BPM)**.
- **Botón `write`**: Guardar preset o exportar `.syx` para hardware.
- **Botón `power on/off`**: Mostrar/ocultar el teclado MIDI virtual integrado.
- **Botones `bank ▲/▼` y `prog ▲/▼`**: Cambiar bancos y presets al instante.

---

## Compilación Local desde Código Fuente

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```
