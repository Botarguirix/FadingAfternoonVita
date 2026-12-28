# 60 imágenes por segundo sin acelerar el juego

El juego calcula 30 pasos por segundo. La pantalla recibe 60 imágenes: la mitad son pasos y la otra mitad, puntos medios.

1. En cada paso se graba lo que el juego dibuja: piezas, de quién es cada una y su punto de apoyo (`gfx::grabaIni/grabaFin`).
2. Cada pieza se busca en el paso anterior (mismo dueño y mismo dibujo; si cambia el número de piezas, la más cercana; la que no tiene pareja sigue a su dueño) y se anota cuánto se ha movido. La cámara, igual.
3. Entre pasos se repinta desplazando pieza y cámara la parte que toca (`gfx::repinta`). Con la cámara lenta (15 y 10 pasos) salen 3 y 5 intermedias.

- **Solo se desplaza:** ni se deforman dibujos ni se inventan posturas. Las animaciones van a la velocidad del original.
- **Coste:** la imagen se ve un refresco (1/60 s) más tarde que sin intermedias.
- **No se mezcla** al cambiar de lugar, si algo salta más de 48 puntos en un paso, ni si el juego hace algo que no se sabe repintar (el registro lo dice en `[60]`).
- La lógica no se entera: las intermedias no ejecutan código del juego.
- **Diferencia posible:** las piezas giradas o escaladas se ven algo más finas en las intermedias, porque se pintan a la resolución de la pantalla.

Comprobado en PC al caminar (1 punto por paso): el fondo avanza 2 píxeles de pantalla en cada imagen, con diferencia 0 (`work/medidas/avance.py`).

**Fundidos:** el juego estira su lienzo con la mezcla puesta, y donde quedó transparente se oscurece. Las intermedias aplican lo mismo al final; si no, parpadea. En PC, 33 parejas intermedia/lienzo con el mismo brillo (diferencia máxima 0,17 de 255).
