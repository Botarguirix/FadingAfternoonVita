# Fading Afternoon PS Vita — Roadmap

Leyenda: ✅ visto en la Vita · 🖥️ solo en PC (Vita3K incluido; se indica) · ⬜ pendiente.
Orden pedido por el usuario: **completo en Vita3K primero, consola después.**

## Qué falta
| Lo puede hacer la IA | Solo el usuario | Abierto |
|---|---|---|
| Medir a 500/222; publicar estos cambios | Jugar y escuchar en la Vita; subir relojes | La palabra «Volume» sale en inglés salvo en español |

## Hitos
| # | Hito | Estado |
|---|---|---|
| H0 | Copia comprobada, juego medido y ruta propuesta ([VIABILIDAD](VIABILIDAD.md)) | 🖥️ |
| H0b | El motor de Ringo sin adaptar abre el juego en PC: idioma, prólogo, primeras escenas y entrada en 56 lugares | 🖥️ |
| H1 | PC: velocidad correcta (30 pasos, cámara lenta) y las 4 funciones que faltan | 🖥️ |
| H2 | PC: imágenes por trozos y lámina suelta `texgroup_spring_0.yytex` | 🖥️ |
| H3 | PC: peleas, coche, mapa, tiendas, minijuegos, estaciones, guardar y continuar, finales | 🖥️ vistos por partes; historia completa y finales jugados, ⬜ |
| H4 | Vita3K propio en `work/vita3k/`: arranca y prepara los datos desde los archivos de Steam | 🖥️ prólogo, pausa y 58 lugares; preparados allí solo 3 de 41 láminas, iguales a las del PC |
| H5 | Vita3K: juego completo, sin errores y con todos los idiomas | ⬜ |
| H6 | Vita: arranca y prepara los datos; imagen, mandos y sonido | ✅ arranque, preparación (10 min) e imagen (28-12-2026, a 333/111); mandos y sonido ⬜ |
| H7 | Vita: 50-60 imágenes en las zonas pesadas, con memoria, sonido y núcleos medidos (objetivo cambiado por el usuario el 28-12) | ✅ 58 lugares a 333/111: mínimo 57,7, media 58,9 |
| H8 | Vita: partida completa jugada por una persona | ⬜ |
| H9 | Publicación: VPK solo con el motor | ✅ 0.5 preliminar (28-12-2026) |

## Comprobado en PC (28-12-2026)
| Qué | Resultado |
|---|---|
| Prólogo, tren, mapa, cambio de día, guardado automático y «Continue» | 🖥️ sin avisos |
| Peleas | 🖥️ inicio, golpes, agarres, 10 rivales vencidos, derrota y derribo (hay que haber aprendido la técnica) |
| 40 actividades (tiendas, ruleta, póker, billar, béisbol, préstamos, dormir…) | 🖥️ responden, 0 avisos; no se han jugado enteras |
| Los 9 idiomas: menú, título y primeras escenas | 🖥️ |
| Estaciones, hospital, créditos completos, imagen final y vuelta al título | 🖥️ forzados desde dentro |
| Coche propio (subir y conducir) y entrega en comisaría (lugar 72 → 555, la cárcel) | 🖥️ forzados desde dentro; compra completa con el vendedor (color, pago y despedida) |
| Modo Rumble: aparece al ganar su logro; lugar, estación, clima, traje y pelea | 🖥️ PC y Vita3K, sin avisos |
| En Vita3K: continuar, pelea, póker, billar, béisbol, hotel, coche, español y japonés | 🖥️ sin avisos |
| En Vita3K: 3 minutos con botones al azar | 🖥️ 60 imágenes y 30 pasos por segundo, sin avisos |

- 333 y 555 no son lugares: son la salida al tren o al coche y la vuelta a la cárcel.
- Fallo del juego original que se respeta: al dejar de fumar apoyado en el balcón y correr, se atraviesa la pared (el propio juego apaga ese choque un instante).
- Por comparar con el original en marcha: fundidos algo más oscuros y nubes bajo algún decorado.

## Piezas del motor
| Pieza | Estado |
|---|---|
| Lector de datos, lógica, dibujo, sonido y guardado (de Ringo) | 🖥️ abren este juego; sonido y guardado sin comprobar aquí |
| Respetar la velocidad que pide el juego; 60 imágenes con posiciones intermedias ([cómo](SESENTA.md)) | 🖥️ |
| Imágenes por trozos de 128×128, sin perder color | 🖥️ |
| Sonido por debajo de 1 ms por fotograma | ⬜ |
| Botones de la Vita en los avisos del juego (dibujos propios) | 🖥️ PC y Vita3K |
| Pantalla de carga con imagen, porcentaje y versión de Steam; mensaje claro si faltan los datos | 🖥️ Vita3K; el mensaje, en PC |
| Pantalla inicial con volumen e idioma | ✅ menú de opciones del original con idioma y volumen (visto en la Vita 28-12) |
| Logros locales y sus cuentas (`logros.txt`): se guardan, avisan y abren el modo Rumble | 🖥️ PC y Vita3K |
| Menú del port (SELECT + START): FPS, gatillos táctiles, mantener la velocidad y logros | 🖥️ PC |
| Herramienta del VPK personal (`tools/vpk_personal.py`): comprueba la versión del juego y compila | 🖥️ PC; ese VPK no se ha probado en una Vita |
| Dos VPK: de jugar y de pruebas | 🖥️ los dos compilados; el de jugar, visto hasta el menú en Vita3K |

## Última build
| Fecha | VPK (SHA-256) | RAM pico | VRAM pico | Sonido/fotograma | Núcleos 0/1/2/3 | fps | Relojes | Estado |
|---|---|---|---|---|---|---|---|---|
| 28-12-2026, pruebas | `fecc5b7e…1d3d3e64` | 63 MiB de datos + 37 de gráficos (reservado: 128 + 104) | 71,5 MiB (reservado: 96) | 0,1-0,3 ms por bloque de 1024 muestras (pico 6,4) | sin medir: Vita3K no sirve para eso | 60 | los de Vita3K | 🖥️ solo Vita3K |
| 28-12-2026, jugar | `ede831d1…d041f641` | igual | igual | igual | sin medir | 60 | los de Vita3K | 🖥️ solo Vita3K, hasta el menú |

Memoria: pico de los 58 lugares, con cuenta propia (`comun/mem_vita.cpp`, solo VPK de pruebas), medido con la compilación rápida del mismo código. **Los 87 y 95 MiB apuntados antes no valían:** en Vita3K `vglMemFree` contesta lo mismo para todos los depósitos. El pico de 71,5 MiB y los 3 minutos al azar son de la build anterior (`2ac6ce90…`), igual salvo logros, menú del port y pantalla de carga.

## Cambios respecto al original
Los avisos muestran los botones de la Vita en lugar de los de Xbox o teclado. Los logros se guardan en la consola, sin Steam.

## Release 0.5 (preliminar, 28-12-2026)
Visto en la Vita (333/111): arranque, preparación (10 min), menú, ~5 min de juego con botones automáticos, ~60 fps salvo una calle concurrida; RAM ~101 MiB, VRAM ~51 MiB, sonido 0,3–0,5 ms (pico 29).
Sin probar en la consola: persona jugando, sonido escuchado, 500/222, coche, resto de idiomas, carga por núcleo, historia hasta un final.
Herramienta del VPK personal (sin VitaSDK): ejecutada en PC; ese VPK no se ha instalado en una Vita.

## En la Vita, 28-12-2026 (tras la 0.5, sin publicar)
| Qué | Resultado |
|---|---|
| Recorrido de los 58 lugares | ✅ mínimo 57,7 imágenes/s; errores solo en 333 y 555, que no son lugares |
| Núcleos (calle con gente) | 0: 18-34 %; 1: 11-12 %; 2: 2 %; 3: 16-22 %. No hizo falta repartir más |
| Memoria y sonido al final del recorrido | 67 MiB de montón + 36 de gráficos; VRAM 81 MiB; sonido 0,33 ms (peor 1,62) |
| Volumen e idioma se guardan | ✅ 80 % y ruso, al reabrir |
| Aviso con un data.win que no es | ✅ «Versión sin probar» |
| Letra elegida en los diálogos | ✅ vista con Jersey 15 |
| Un solo eboot.bin en los dos VPK; registro con [..-bound]; letras (original, 15 y propias; sin las del sistema) | ✅ |

## Release 0.6 (preliminar, 28-12-2026)
Lo de la tabla anterior: letras elegibles, registro con carga por núcleo y etiquetas, un solo programa para los dos VPK y README bilingüe.
