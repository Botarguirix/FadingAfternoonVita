# Fading Afternoon para PS Vita (port no oficial)

Motor propio que ejecuta en la PS Vita tu copia de **Fading Afternoon** (de yeo), comprada en Steam.
Este repositorio y el VPK **no incluyen el juego**: hay que tener los archivos originales.

> Versión preliminar. Lee el apartado **Estado** antes de instalar.

## Qué hace falta
- PS Vita con HENkaku / h-encore y `libshacccg.suprx` en `ur0:data/`.
- El juego de Steam (versión probada: 1.0.0.0, build 21324752).
- Unos 900 MB libres en la tarjeta.

## Instalación
1. Instala `FadingVita.vpk` (página de *Releases*).
2. Crea en la Vita la carpeta `ux0:data/fading/`.
3. Copia en ella, desde la carpeta del juego en Steam: `data.win`, `options.ini` y `texgroup_spring_0.yytex`.
4. Abre el juego. La primera vez prepara las imágenes: tarda unos minutos y no hay que cerrarlo.

## VPK personal (opcional)
En *Releases* está también `FadingVita_vpk_personal.zip`. Descomprímelo, deja al lado `FadingVita.vpk` y, si quieres,
tus imágenes en una carpeta `imagenes/`, y ejecuta (hace falta Python 3; no hace falta VitaSDK):

```
python vpk_personal.py "<carpeta del juego en Steam>"
```

Comprueba que tu versión del juego es la admitida y deja `FadingVita_personal.vpk`. No lleva datos ni código del juego.

## Controles
| Botón | Acción |
|---|---|
| Cuadrado | Acción / aceptar |
| Cruz | Patada, fumar, casa |
| R | Objeto |
| L | Consejos |
| START | Pausa |
| SELECT + START | Menú del port (FPS, gatillos táctiles, logros) |

En el coche hay que mantener derecha para acelerar, como en el original.

## Diferencias con el original
- 60 imágenes por segundo con posiciones intermedias; la velocidad del juego no cambia.
- El menú de opciones deja elegir idioma y volumen (sobran la escala, la pantalla completa y el teclado).
- Los avisos muestran los botones de la Vita.
- Los logros se guardan en la consola.

## Estado
Visto en una PS Vita (28-12-2026, relojes 333/111): arranque, preparación de imágenes (unos 10 minutos la primera vez),
menú y unos 5 minutos de juego en español, casi siempre a 60 imágenes por segundo; en una calle con mucha gente hubo
tirones. Memoria: unos 101 MiB generales y 51 MiB de vídeo.

**Sin probar en la consola:** una persona jugando con los botones, el sonido escuchado, 500/222 MHz, el coche y el resto
de idiomas. La historia no se ha jugado seguida hasta un final. Detalles en [docs/ROADMAP.md](docs/ROADMAP.md).

## Compilar
Con [VitaSDK](https://vitasdk.org) y vitaGL:

```
cmake -S . -B build/jugar -G Ninja -DVITA=ON -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake
cmake --build build/jugar
```

## Créditos
- Juego: **yeo**. Este port no está afiliado ni respaldado por su autor.
- Motor basado en [TFORIVita](https://github.com/Botarguirix/TFORIVita).
- [vitaGL](https://github.com/Rinnegatamante/vitaGL) y VitaSDK. `stb_image` y `stb_truetype` de Sean Barrett (dominio público).
- Letra de la pantalla de carga: Jersey 15 (licencia OFL, incluida en `vita/carga/licencias/`).

Licencia del código: MIT. Las imágenes que muestran arte del juego pertenecen a su autor.
