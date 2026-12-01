# Plan de la fase 2: llevar gbarecomp a la 3DS

Analisis de gbarecomp (commit `75540b2`) y MegaManZeroRecomp (commit `347c20f`),
hecho el 2026-11-30, antes de tener las ROMs.

## 1. Como esta organizado gbarecomp

gbarecomp tiene tres capas, mas el codigo generado de cada juego:

| Capa | Carpeta | Lineas | Que hace | Depende de |
|---|---|---|---|---|
| CPU | `src/armv4t/` | ~3.400 | Estado del ARM7, despacho de funciones, interprete de respaldo | nada |
| Hardware GBA | `src/gba/` | ~14.900 | Bus de memoria, PPU (video), audio, DMA, timers, IRQ, guardado, BIOS | `armv4t` |
| Runtime | `src/runtime/` | ~36.500 | Ventana, audio e input del PC, lanzador, mods, netplay, multijugador, autocuracion con DLL/tcc, diagnosticos | `gba`, SDL2, Windows |
| Codigo del juego | `generated/` (en cada juego) | depende del juego | Las funciones del juego traducidas a C++ | `armv4t` |

Mega Man Zero 1 tiene 10.885 funciones recompiladas, repartidas en 16 archivos.

## 2. Prueba de portabilidad (hecha)

Compile **todo `armv4t` + `gba` (34 archivos)** con un compilador cruzado de ARM
de 32 bits, con las mismas opciones de CPU de la 3DS:

```
-marm -march=armv6k -mtune=mpcore -mfpu=vfp -mfloat-abi=hard -std=c++20 -O2
```

Resultado: **34 de 34 archivos compilan sin ningun cambio** (~700 KB de objetos).
El nucleo es C++20 portable: no usa instrucciones de x86, ni Windows, ni SDL.

Esto fue con el compilador de Linux para ARM, no con devkitARM. Falta repetirlo
con devkitARM, pero es una muy buena senal.

Notas:
- Hay que activar las excepciones de C++: varios archivos usan `throw`/`try`.
  (Nuestro Makefile actual usa `-fno-exceptions`.)
- Necesita los submodulos de gbarecomp (`external/arm-recomp-core`, etc.).
- Hay que compilar en modo ARM (`-marm`). En modo Thumb con hard-float, gcc falla.

## 3. Que se reutiliza y que se reemplaza

**Se reutiliza tal cual:** `src/armv4t/`, `src/gba/`, `external/arm-recomp-core`,
el codigo generado del juego y el modo de BIOS "Native" (sin imagen de BIOS).

**Se reemplaza:** `src/runtime/` completo. Es la parte dependiente de Windows/SDL
y trae muchas cosas que la 3DS no necesita (mods, netplay, lanzador, diagnosticos
por TCP, autocuracion con DLL). En su lugar escribimos un runner pequeno propio
que haga solo esto:

1. Cargar la ROM desde la SD.
2. Crear el bus de la GBA y activar la BIOS nativa.
3. Ejecutar el juego cuadro a cuadro.
4. Mostrar la imagen: lo que ya hace nuestra fase 0b.
5. Reproducir el audio: lo que ya hace nuestra fase 0c.
6. Leer los botones y guardar la partida en la SD.

Referencia util: `src/runtime/host_window_web.cpp` (525 lineas) es el backend del
navegador, una implementacion pequena de la misma interfaz que la del PC
(`host_window.h`). Muestra exactamente lo que el runtime espera del "host":

- `present(const uint8_t* rgb888)`: un cuadro de 240x160 en RGB888 (3 bytes por pixel).
- `push_audio_block(const int16_t*, n, rate)`: muestras de audio (el valor
  predeterminado es 65536 Hz).
- `pump()`: eventos y botones.

Datos para nuestro codigo:
- La GPU de la 3DS acepta texturas RGB8, asi que el cuadro RGB888 se puede copiar
  sin convertir (`GPU_RGB8` + `GX_TRANSFER_FMT_RGB8`).
- El audio llega a 65536 Hz: o configuramos ndsp a esa frecuencia, o remuestreamos
  a 32768 Hz (la mitad de trabajo para el DSP).

## 4. Riesgos, de mayor a menor

### 4.1 Memoria (el riesgo principal)
- Un juego recompilado ocupa mucho codigo: el build de Minish Cap para Windows
  tiene ~36 MiB de codigo maquina x64. Mega Man Zero es mas chico (10.885 funciones),
  pero no sabemos cuanto pesa hasta generarlo.
- A eso hay que sumarle la ROM (8 MiB en MMZ1) y la memoria de la GBA.
- La Old 3DS deja aproximadamente 64 MB a una aplicacion.
- Mitigaciones: compilar el codigo generado con `-Os` (y probar Thumb, que es mas
  compacto), dejar fuera todo lo que no sea necesario, y **medir el tamano apenas
  tengamos el codigo generado**. Es lo primero que hay que verificar.

### 4.2 Cobertura del codigo
En el PC, si el juego llega a una funcion que no estaba recompilada, gbarecomp la
compila en el momento con gcc o tcc y la carga como DLL. En la 3DS eso no se puede
hacer facilmente. Solo tendremos:
- El codigo recompilado de antemano (rapido).
- El interprete de respaldo (lento).

Por eso, antes de pasar a la 3DS hay que jugar el juego en el PC con
`play-discovery` hasta que la cobertura este completa, igual que hace el autor.

### 4.3 Velocidad
- La PPU de gbarecomp dibuja por software, pixel a pixel. Nuestro patron de prueba
  tardo 2,2 ms en la Old 3DS; la PPU real va a costar bastante mas.
- Cartas guardadas: usar el segundo nucleo de la CPU para el video, o dibujar las
  capas de la GBA con la GPU.

## 5. Plan de trabajo

| Paso | Que | Necesita ROM |
|---|---|---|
| 2.1 | Compilar `armv4t` + `gba` con devkitARM dentro de nuestro proyecto y medir el tamano | No |
| 2.2 | Runner minimo: bus + BIOS nativa + bucle de cuadros + video/audio/input de la fase 0 | No para escribirlo |
| 2.3 | Probar el runner con un juego homebrew libre de GBA (sin ROM comercial) usando el interprete | No |
| 2.4 | Generar el codigo de MMZ1, medir memoria, hacerlo correr en Azahar y en la Old 3DS | Si (MMZ1) |
| 2.5 | Optimizar (memoria, PPU, segundo nucleo) | Si |
| 2.6 | Crear la configuracion de MMZ3 (`game.toml`) y cubrir su codigo con `play-discovery` en el PC | Si (MMZ3) |

Los pasos 2.1 a 2.3 se pueden hacer mientras llegan los cartuchos.


## 6. Medicion real (2026-12-01)

Codigo generado de Mega Man Zero (USA), 16 shards + tabla de despacho,
compilado con devkitARM (`-Os -marm -march=armv6k -mfloat-abi=hard`):

| Parte | Tamano |
|---|---|
| 16 shards de funciones recompiladas | ~19,2 MB |
| Tabla de despacho | ~1,8 MB |
| **Total codigo generado** | **21,0 MB** |

Presupuesto estimado en la Old 3DS (~64 MB para la aplicacion):

| Parte | Tamano |
|---|---|
| Codigo generado (-Os) | 21 MB |
| ROM | 8 MB |
| Nucleo gbarecomp + runner + libctru | ~2-3 MB (por medir) |
| Memoria GBA + buffers de video/audio | <1 MB |
| **Total estimado** | **~32 MB** |

Conclusion: **cabe, con margen**. El riesgo de memoria baja de "principal" a "controlado".
MMZ3 tiene la misma ROM de 8 MB y el mismo motor, asi que se espera un tamano similar.
