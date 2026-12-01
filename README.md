# mmz3-3ds

Port nativo de Mega Man Zero 3 (GBA) a Nintendo 3DS. Proyecto personal.

Este repositorio no incluye ningun dato del juego. Cada persona debe usar su propia copia.

## Estructura

```
mmz3-3ds/
  Makefile       instrucciones de compilacion
  README.md      este archivo
  .gitignore     archivos que git debe ignorar
  source/        codigo fuente (.c)
  include/       headers propios (.h)
  data/          archivos binarios que se incrustan en el programa
```

## Compilar

1. Abre la terminal MSYS2 de devkitPro.
2. Entra a la carpeta del proyecto, por ejemplo:
   `cd /c/Users/Usuario/Documents/mmz3-3ds`
3. Ejecuta `make`.
4. El resultado es `mmz3-3ds.3dsx`.

`make clean` borra todo lo compilado.

## Probar

- Azahar: Archivo > Cargar archivo > `mmz3-3ds.3dsx`
- 3DS: copiar el `.3dsx` a `SD:/3ds/` y abrirlo desde el Homebrew Launcher.

## Mediciones en Old 3DS

Fase 0b (pantalla GBA virtual, escala 1.5x, filtro nearest), 2026-11-30:

| Medida | Valor |
|---|---|
| FPS | 59.9 |
| Dibujo CPU (240x160, patron de prueba) | 2.20 ms |
| Copia a textura | 0.20 ms |
| CPU de citro2d | 1.5-1.6 ms |
| GPU (en paralelo) | 2.0-2.2 ms |

Total en CPU: ~4 ms de 16.7 ms por cuadro. Quedan ~12 ms para el juego.
El patron de prueba es mucho mas simple que el dibujo real de la GBA
(capas de tiles, sprites, paletas, efectos), asi que el costo real sera mayor.

## Fases

- [x] Fase 0: base (video en ambas pantallas, entrada, medicion de rendimiento)
- [x] Fase 0b: pantalla GBA virtual (buffer 240x160 -> textura -> pantalla)
- [ ] Fase 0c: audio
- [ ] Fase 1: MMZ3 en gbarecomp en PC
- [ ] Fase 2: host de 3DS para gbarecomp
- [ ] Fase 3: rendimiento en Old 3DS
- [ ] Fase 4: extras (pantalla inferior, 3D, etc.)
