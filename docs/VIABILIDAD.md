# Viabilidad: Fading Afternoon en PS Vita

Fecha: 27-12-2026. Medido en PC sobre la copia del usuario; **nada se ha probado aún en Vita3K ni en la consola**.
Leyenda: 📏 medido aquí · ⚠️ estimación · ✅ medido en la Vita con otro port.

## La copia
Steam · App ID 1687000 · build **21324752** · depósito 1687001 (manifiesto 8020428022891335422). Ejecutable 1.0.0.0.

| Archivo | Bytes | SHA-256 |
|---|---|---|
| `data.win` | 706.180.856 | `5efe323afef920131dd2c48b152d72c5f63fd0f5d504994d840241c76e14ccc4` |
| `fading afternoon.exe` | 8.563.200 | `cd3251122a8bcd6fa05f942ef0b9695e603ffe24252891d76dbb93d477694d08` |
| `texgroup_spring_0.yytex` | 963.872 | `3fa4efffcf45cef833dea00fedf3d16e30a0d792e1b99f43dd4878189c11bcbc` |
| `steam_api64.dll` | 298.856 | `a44e5537939ae4eebc69000589aa9b2437a667813a1657cc779198bae9b815a9` |
| `Steamworks_x64.dll` | 436.736 | `56cd52eeabb09d4965e28e33a68e45a34f8f97f0eaf7b24a29b7bd674da450a0` |
| `options.ini` | 189 | `64ee2a36ebb3fdecd8116307c0800cb2bf362ae5963252de7eb0ce4fe80844dd` |

Sin señales de pirateo: instalada por Steam, la suma de los archivos da los 716.443.709 bytes del manifiesto y `steam_api64.dll` lleva firma válida de Valve.

## El juego por dentro 📏
| Dato | Fading Afternoon | Ringo Ishikawa |
|---|---|---|
| Motor | GameMaker 2.3+, bytecode 17, no YYC | igual |
| Códigos / guiones / objetos / sprites | 1941 / 733 / 254 / 1489 | 1357 / 575 / 174 / 452 |
| Funciones enlazadas | 671; faltan 4 | 592; 0 |
| Extensiones / shaders | Steamworks y Superedit / 1 (letras) | iguales |
| Láminas de imagen | 41: 2.076 MiB en color completo, 519 en 8 bits | 6: 200 MiB |
| Sonido | 99 `ogg` (381 MiB) y 235 efectos (60 MiB) | 102 MiB |
| Velocidad que pide el juego | 30 pasos/s; 10 y 15 en cámara lenta | 30 en lo probado |
| Trabajo de lógica por paso, máximo visto | 15.660 instrucciones | 16.838 |

Faltan `texture_is_ready`, `texture_flush`, `texturegroup_get_status` y `get_string`.

## Imágenes: el punto decisivo 📏
- Cargar láminas enteras no cabe: solo el verano, los personajes y lo común pasan de 250 MiB en 8 bits.
- En 56 lugares, contando trozos de 128×128, cada uno usa de 1,4 a 5,5 MiB en 8 bits (hasta 22 en color completo) y cada fotograma, 1,3 como mucho.
- Las 41 láminas en trozos y comprimidas sin pérdida ocupan unos 155 MiB en la tarjeta (falta sumar la lámina suelta de primavera).
- Por eso se propone **cargar solo los trozos necesarios, en color exacto**.
- Límite de la medida: una partida nueva, con visitas de 4 segundos. Faltan peleas grandes, coche y otras estaciones.

## Caminos
| Camino | Trabajo | Riesgo | Publicable |
|---|---|---|---|
| **A. Motor de Ringo + imágenes por trozos** (recomendado) | Bajo-medio | Tirones si los trozos llegan tarde | Sí, solo el motor |
| B. Láminas enteras en 8 bits, como Ringo | Menor | No cabe | — |
| C. Traducir la lógica a C++ | Mucho | El VPK llevaría código derivado | No |

Dibujo: **vitaGL**. Ya está probado con este motor en la consola. sceGxm directo obligaría a rehacerlo sin una necesidad medida; vkvita es experimental, GPL-3.0 y compensa solo si el juego ya usa Vulkan.

## Presupuesto
| Recurso | Límite | Previsión ⚠️ | De dónde sale |
|---|---|---|---|
| CPU | 33,3 ms | 6-10 ms | Ringo: 5-7 ms por fotograma en pelea a 444 MHz ✅, con lógica parecida |
| GPU | 33,3 ms | holgada | 240×135 ampliado ×4; 7-40 dibujos por fotograma 📏 |
| RAM | 381 MiB | 130-170 MiB | Ringo: 76 ✅; más datos, código y reserva de imágenes |
| VRAM | 112 MiB | 60-80 MiB | 48-64 para trozos + ~14 de pantalla y motor |
| Sonido | 1 ms por fotograma | 0,2-1,4 ms sin optimizar | Ringo: 0,1-0,9 ms por cada 21 ms de audio ✅ |
| Tarjeta | — | ~0,9 GB | 716 MB del juego + 155 MiB preparados |
| Primer arranque | — | 5-15 min, una vez | Ringo: 55 s con 3 láminas grandes ✅; aquí equivalen a unas 32 |

## Qué irá justo
1. **Lectura de la tarjeta** al entrar en un lugar: hasta 22 MiB que leer y descomprimir. Hay que adelantarla en otro núcleo.
2. **Sonido:** puede pasar de 1 ms; hay recetas probadas en Fighties.
3. **Primer arranque largo:** debe poder cortarse y seguir.

## 30 o 60
El original calcula 30 pasos por segundo. A 60 iría al doble de velocidad o repetiría cada imagen. Recomendé 30 fijos; **el usuario eligió 60** y se hace con posiciones intermedias ([cómo](SESENTA.md)).
El motor de Ringo fuerza 60 pasos (`runner/main.cpp`): ya está cambiado aquí. Conviene revisar también el port de Ringo, que pide 30.

## Qué se podrá publicar
Un VPK solo con el motor y un repositorio sin nada del juego. Cada persona copia sus archivos de Steam y la Vita los prepara; no hace falta convertidor de PC.

## Documentación consultada (27-12-2026)
Repositorios en GitHub: [vitaGL](https://github.com/Rinnegatamante/vitaGL) (activo, 18-12-2026), [vkvita](https://github.com/DrDecki/vkvita), [DMR](https://github.com/GrapheneCt/DMR) (tope de 381 MiB, probado por su autor en 3.65), [CapUnlocker](https://github.com/GrapheneCt/CapUnlocker) (cuarto núcleo) y [psp2-tooling](https://github.com/Grarak/psp2-tooling) (Linux y DevKit; no hace falta).
También [VitaSDK](https://docs.vitasdk.org/group__SceGxmUser.html) y la [wiki de Vita](https://wiki.henkaku.xyz/vita/Physical_Memory), solo las páginas de memoria, procesador y gráfica: 4 núcleos Cortex-A9, 512 MiB de RAM y 128 MiB de memoria gráfica en total. psdevwiki rechaza la lectura automática (403).

Repetir las cifras: `work/medidas/` (parche de medida para el motor de Ringo `09f91f1`, analizadores y registros).
