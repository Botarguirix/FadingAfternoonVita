# Checkpoint

**28-12-2026.** 0.6 publicada con: un eboot para los dos VPK (build/jugar), letras, etiquetas y núcleos en el registro, README bilingüe. Probado en la Vita (333/111). Ninguna consola reservada.

- **Siguiente paso:** ver «Qué falta» en ROADMAP.
- **Jugar por órdenes en PC:** `tools/vivo.sh` (abre una partida, manda botones, mira o cambia variables, llama a funciones del juego con `haz`); `tools/azar.py` da un guion de botones al azar repetible.
- **Lo mismo en Vita3K:** `tools/vivo3k.sh` (solo VPK de pruebas).
- **Compilar:** PC `ninja -C build/pc musgo`; Vita `ninja -j4 -C build/vita`; para diagnosticar, `build/vd` (opción `RAPIDA`, compila en un minuto; no sirve para medir).
- **Probar:** `tools/vita3k.ps1 -Segundos N`; opciones en `work/vita3k/fs/ux0/data/fading/prueba.txt`, una por línea. Con partida guardada, el guion de botones pulsa «Salir»: apartar antes `partidas/`.
- **Interruptores:** `--traza N` (cada evento desde ese paso), `--regya 1` (registro al momento), `--sonido 0-4`, `--lienzo 1` (sin intermedias).
- **Comprobar:** `tools/compara_suelo.sh`, `work/pausa/par.py`; `tools/donde.py` dice dónde llama el juego a una función.

## Fallos resueltos
- Logros y cuentas de Steam no se guardaban, y sin ellos no se abría el modo Rumble (`runner/extra.cpp`, `logros.txt`).
- Menú del port sin letras: buscaba la letra de Ringo; ahora usa `font6_spanish`.
- Letras del marcador descolocadas un instante en las imágenes intermedias: al cambiar el número de letras se emparejaban mal. Ahora se emparejan por dueño y dibujo (`gfx::grabaFin`).
- Cierre al empezar partida en Vita3K: ocurría en el dibujo de `object95`, que crea lienzos y los lee. Se calcula en el procesador (`atajoForma`), con el mismo resultado que el original en 499 comprobaciones y 116 imágenes. La causa dentro de Vita3K o vitaGL no se conoce; en consola, sin comprobar.
- Lienzo de altura impar (135): en Vita3K no se pinta la última fila. Se reserva par por dentro.
- Parpadeo en los fundidos: las imágenes intermedias no aplicaban la transparencia del lienzo.
- Archivos leídos y escritos desde tres hilos: ahora hay una sola puerta (`plat::abreF`). Es prevención: no era la causa del cierre.
