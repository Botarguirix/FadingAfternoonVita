# Fading Afternoon PSVITA

**ULTRA IA VIBECODED!** · [Español](#español) · [English](#english)

![Mapa de controles de PS Vita / PS Vita control map](docs/controls.png)

## Español

Motor propio que ejecuta en la PS Vita tu copia de **Fading Afternoon** (de yeo), comprada en Steam. No es un emulador.
Este repositorio y el VPK **no incluyen el juego**: los datos salen de tu copia.

**Versión 0.6 (preliminar)** · Title ID `FADE00001` · Estado: arranca y se juega en la consola; nadie lo ha terminado todavía.

### 🤖 Proyecto 100 % "vibecoded"
El código, las herramientas, las pruebas y la documentación los ha escrito una IA (Claude Code). El usuario dirige, prueba y opina.
Puede haber errores que nadie haya revisado a mano.

| Modelo de IA | Uso |
|---|---|
| **Claude Opus 5.6** (Anthropic) | Modelo principal: motor, adaptación y pruebas |
| **Claude Sonnet 5.6** (Anthropic) | Pruebas en la consola, publicación y documentación |

### ⚠️ Aviso legal
Port no oficial, sin relación con yeo ni con la distribuidora. Hace falta tener el juego comprado. No se reparten datos,
sonido ni código del juego. Las imágenes del icono, la LiveArea y la pantalla de carga muestran arte que pertenece a su autor.
Guarda copia de tus partidas.

### Versión de Steam necesaria
**1.0.0.0, build 21324752** (App ID 1687000). SHA-256 de `data.win`:
`5efe323afef920131dd2c48b152d72c5f63fd0f5d504994d840241c76e14ccc4`

### Requisitos
- PS Vita con HENkaku / Enso, VitaShell y `libshacccg.suprx` en `ur0:data/`.
- Unos 900 MB libres.
- **Relojes:** el port no los cambia. Se ha probado a 333 MHz; subirlos (500/222) es decisión tuya y da más calor y desgaste.

### Instalación
1. Descarga `FadingVita.vpk` de *Releases* e instálalo.
2. Crea `ux0:data/fading/` y copia, desde la carpeta del juego en Steam: `data.win`, `options.ini` y `texgroup_spring_0.yytex`.
3. Abre el juego. La primera vez prepara las imágenes (unos 10 minutos): no lo cierres.

### Controles
| Botón | Acción |
|---|---|
| Cruceta / stick izquierdo | Moverse y elegir |
| Cuadrado | Acción / aceptar |
| Cruz | Patada, fumar, casa |
| R | Objeto |
| L | Consejos |
| START | Pausa |
| SELECT + START | Menú del port: FPS, gatillos táctiles, mantener la velocidad, letra y logros |

El mapa se regenera con `python tools/make_controls.py`.

### Diferencias con el original
- 60 imágenes por segundo con posiciones intermedias; la velocidad del juego no cambia.
- El menú de opciones deja elegir idioma y volumen.
- Se puede cambiar la letra: la del juego, 15 incluidas o las `.ttf` que pongas en `ux0:data/fading/fuentes/`.
- Los avisos muestran los botones de la Vita. Los logros se guardan en la consola.

### VPK personal (opcional)
`FadingVita_vpk_personal.zip` (en *Releases*) comprueba tu versión del juego y hace un VPK con tus propias imágenes.
Descomprímelo junto a `FadingVita.vpk`, pon tus imágenes en `imagenes/` y ejecuta (Python 3; no hace falta VitaSDK):

```
python vpk_personal.py "<carpeta del juego en Steam>"
```

### Compilar
Con [VitaSDK](https://vitasdk.org) y vitaGL:

```
cmake -S . -B build/jugar -G Ninja -DVITA=ON -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake
cmake --build build/jugar
```

Salen `musgo.vpk` (para jugar) y `pruebas.vpk` (pruebas automáticas), con el mismo programa.

### Créditos
- Juego: **yeo**.
- Motor basado en [TFORIVita](https://github.com/Botarguirix/TFORIVita).
- [vitaGL](https://github.com/Rinnegatamante/vitaGL), VitaSDK, `stb_image` y `stb_truetype` de Sean Barrett.
- Letras con licencia SIL OFL 1.1 (avisos en `vita/fuentes/licencias/`).
- Código: licencia MIT.

### Documentación
[Estado y pendientes](docs/ROADMAP.md) · [Viabilidad](docs/VIABILIDAD.md) · [Los 60 fps](docs/SESENTA.md)

## English

A custom runner (not an emulator) that plays **your own Steam copy** of *Fading Afternoon* by yeo on the PS Vita.
Neither this repository nor the VPK contains game data or game code.

**Version 0.6 (preview).** It boots and plays on real hardware; nobody has finished the game on it yet.

**100 % vibecoded:** code, tools, tests and docs were written by AI (Claude Opus 5.6 and Claude Sonnet 5.6, Anthropic, through
Claude Code). There may be bugs no human has reviewed.

**Legal:** unofficial port, not affiliated with yeo or the publisher. You must own the game. Icon, LiveArea and loading images
show artwork owned by its author. Back up your saves.

**Required Steam version:** 1.0.0.0, build 21324752 (`data.win` SHA-256 `5efe323a…14ccc4`).

**Install:** install `FadingVita.vpk`; copy `data.win`, `options.ini` and `texgroup_spring_0.yytex` to `ux0:data/fading/`;
have `libshacccg.suprx` in `ur0:data/`. The first launch takes about 10 minutes. About 900 MB free are needed.

**Controls:** see the map above. SELECT + START opens the port menu (FPS, touch triggers, keep speed, font, achievements).
The port does not change the clocks; overclocking is your choice.
