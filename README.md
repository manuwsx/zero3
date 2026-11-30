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
   `cd /c/Users/TU_USUARIO/Documents/proyectos/mmz3-3ds`
3. Ejecuta `make`.
4. El resultado es `mmz3-3ds.3dsx`.

`make clean` borra todo lo compilado.

## Probar

- Azahar: Archivo > Cargar archivo > `mmz3-3ds.3dsx`
- 3DS: copiar el `.3dsx` a `SD:/3ds/` y abrirlo desde el Homebrew Launcher.

## Fases

- [x] Fase 0: base (video en ambas pantallas, entrada, medicion de rendimiento)
- [ ] Fase 0b: audio e imagenes reales
- [ ] Fase 1: MMZ3 en gbarecomp en PC
- [ ] Fase 2: host de 3DS para gbarecomp
- [ ] Fase 3: rendimiento en Old 3DS
- [ ] Fase 4: extras (pantalla inferior, 3D, etc.)
