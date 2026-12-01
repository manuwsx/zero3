// mmz3-3ds - Fase 0c: pantalla GBA virtual + audio
//
// El juego (recompilado) va a generar cada cuadro como una imagen de 240x160
// pixeles en memoria. Este programa simula eso:
//   1. La CPU dibuja un cuadro de 240x160 en un buffer (como lo haria la GBA).
//   2. Ese buffer se copia a una textura de la GPU.
//   3. La GPU dibuja la textura en la pantalla superior, escalada.
// Asi medimos cuanto cuesta cada paso en la Old 3DS.

#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "audio.h"

#define TOP_W 400
#define TOP_H 240

#define GBA_W 240
#define GBA_H 160

// Las texturas de la GPU deben medir potencias de 2
#define TEX_W 256
#define TEX_H 256

// Convierte un color de 8 bits por canal a RGB565.
// (Se llama TO_RGB565 porque libctru ya tiene un RGB565 distinto.)
#define TO_RGB565(r, g, b) ((u16)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

// Copia de buffer lineal (CPU) a textura en formato "tiled" (GPU)
#define TRANSFER_FLAGS \
    (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(1) | GX_TRANSFER_RAW_COPY(0) | \
     GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB565) | \
     GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB565) | \
     GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))

static double ticksToMs(u64 ticks)
{
    return (double)ticks / (SYSCLOCK_ARM11 / 1000.0);
}

// Simula el trabajo de la GBA: dibujar un cuadro completo pixel por pixel
static void renderGbaFrame(u16* fb, int frame, int px, int py)
{
    // Fondo animado
    for (int y = 0; y < GBA_H; y++)
    {
        u16* row = fb + y * TEX_W;
        for (int x = 0; x < GBA_W; x++)
        {
            int v = ((x + frame) ^ (y + (frame >> 1))) & 0xFF;
            row[x] = TO_RGB565(v >> 1, v, 0x80);
        }
    }

    // Barra blanca arriba a la izquierda: sirve para comprobar que la imagen
    // no sale dada vuelta
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 64; x++)
            fb[y * TEX_W + x] = TO_RGB565(0xFF, 0xFF, 0xFF);

    // "Jugador" de 16x16
    for (int y = py; y < py + 16; y++)
        for (int x = px; x < px + 16; x++)
            fb[y * TEX_W + x] = TO_RGB565(0xE0, 0x30, 0x30);
}

int main(void)
{
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    // Buffer donde "dibuja la GBA" (memoria lineal, accesible por la GPU)
    u16* gbaFb = (u16*)linearAlloc(TEX_W * TEX_H * sizeof(u16));
    memset(gbaFb, 0, TEX_W * TEX_H * sizeof(u16));

    // Textura de la GPU
    C3D_Tex tex;
    C3D_TexInit(&tex, TEX_W, TEX_H, GPU_RGB565);
    C3D_TexSetFilter(&tex, GPU_NEAREST, GPU_NEAREST);

    // Solo usamos la parte de 240x160 de la textura de 256x256.
    // Ojo: citro2d interpreta top < bottom como una imagen ROTADA 90 grados,
    // asi que top siempre debe ser mayor que bottom.
    Tex3DS_SubTexture subtex = {
        GBA_W, GBA_H,
        0.0f, 1.0f,                                         // left, top
        (float)GBA_W / TEX_W, 1.0f - (float)GBA_H / TEX_H   // right, bottom
    };
    C2D_Image gbaImage = { &tex, &subtex };

    // Audio (si falla, el programa sigue sin sonido)
    bool audioOk = audioInit();

    C2D_TextBuf textBuf = C2D_TextBufNew(1024);
    C2D_Text text;
    char str[1024];
    char audioLine[128];

    u32 colBlack = C2D_Color32(0x00, 0x00, 0x00, 0xFF);
    u32 colBgBot = C2D_Color32(0x10, 0x10, 0x18, 0xFF);
    u32 colText  = C2D_Color32(0xFF, 0xFF, 0xFF, 0xFF);

    // Modos de escala: 0 = 1x, 1 = 1.5x (llena el alto), 2 = estirado (llena todo)
    int scaleMode = 1;
    const char* scaleNames[] = { "1x (240x160)", "1.5x (360x240)", "estirado (400x240)" };
    bool linearFilter = false;

    int px = (GBA_W - 16) / 2;
    int py = (GBA_H - 16) / 2;
    int frame = 0;

    u64 lastTime = osGetTime();
    int frames = 0;
    float fps = 0.0f;
    double fillMs = 0.0, xferMs = 0.0, audioMs = 0.0;

    while (aptMainLoop())
    {
        // --- Entrada ---
        hidScanInput();
        u32 kDown = hidKeysDown();
        u32 kHeld = hidKeysHeld();

        if (kDown & KEY_START)
            break;

        if (kDown & KEY_A)
            scaleMode = (scaleMode + 1) % 3;

        if (kDown & KEY_B)
        {
            linearFilter = !linearFilter;
            GPU_TEXTURE_FILTER_PARAM f = linearFilter ? GPU_LINEAR : GPU_NEAREST;
            C3D_TexSetFilter(&tex, f, f);
        }

        // Controles de audio
        if (kDown & KEY_X)
            audioSetEnabled(!audioIsEnabled());
        if (kDown & KEY_Y)
            audioNextWave();
        if (kDown & (KEY_L | KEY_R))
        {
            // Subir o bajar un semitono
            float f = audioGetFrequency() * powf(2.0f, (kDown & KEY_R) ? 1.0f / 12.0f : -1.0f / 12.0f);
            if (f < 110.0f)  f = 110.0f;
            if (f > 1760.0f) f = 1760.0f;
            audioSetFrequency(f);
        }

        if (kHeld & KEY_LEFT)  px -= 2;
        if (kHeld & KEY_RIGHT) px += 2;
        if (kHeld & KEY_UP)    py -= 2;
        if (kHeld & KEY_DOWN)  py += 2;
        if (px < 0) px = 0;
        if (py < 0) py = 0;
        if (px > GBA_W - 16) px = GBA_W - 16;
        if (py > GBA_H - 16) py = GBA_H - 16;

        // --- 1. La CPU dibuja el cuadro GBA ---
        u64 t0 = svcGetSystemTick();
        renderGbaFrame(gbaFb, frame, px, py);
        u64 t1 = svcGetSystemTick();

        // --- 2. Copiar el buffer a la textura de la GPU ---
        GSPGPU_FlushDataCache(gbaFb, TEX_W * TEX_H * sizeof(u16));
        C3D_SyncDisplayTransfer(
            (u32*)gbaFb, GX_BUFFER_DIM(TEX_W, TEX_H),
            (u32*)tex.data, GX_BUFFER_DIM(TEX_W, TEX_H),
            TRANSFER_FLAGS);
        u64 t2 = svcGetSystemTick();

        // Promedio suavizado para que los numeros no salten tanto
        fillMs = fillMs * 0.9 + ticksToMs(t1 - t0) * 0.1;
        xferMs = xferMs * 0.9 + ticksToMs(t2 - t1) * 0.1;

        // --- Audio: generar muestras para los buffers libres ---
        u64 t3 = svcGetSystemTick();
        audioUpdate();
        u64 t4 = svcGetSystemTick();
        audioMs = audioMs * 0.9 + ticksToMs(t4 - t3) * 0.1;

        frame++;
        frames++;
        u64 now = osGetTime();
        if (now - lastTime >= 1000)
        {
            fps = frames * 1000.0f / (float)(now - lastTime);
            frames = 0;
            lastTime = now;
        }

        // --- 3. La GPU dibuja la textura en pantalla ---
        float sx, sy;
        switch (scaleMode)
        {
            case 0:  sx = 1.0f;                  sy = 1.0f;                  break;
            case 1:  sx = 1.5f;                  sy = 1.5f;                  break;
            default: sx = (float)TOP_W / GBA_W;  sy = (float)TOP_H / GBA_H;  break;
        }
        float dx = (TOP_W - GBA_W * sx) / 2.0f;
        float dy = (TOP_H - GBA_H * sy) / 2.0f;

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        C2D_TargetClear(top, colBlack);
        C2D_SceneBegin(top);
        C2D_DrawImageAt(gbaImage, dx, dy, 0.0f, NULL, sx, sy);

        C2D_TargetClear(bot, colBgBot);
        C2D_SceneBegin(bot);

        C2D_TextBufClear(textBuf);
        if (audioOk)
            snprintf(audioLine, sizeof(audioLine), "Audio: %s, %.0f Hz, %s",
                     audioIsEnabled() ? "on" : "off",
                     audioGetFrequency(), audioGetWaveName());
        else
            snprintf(audioLine, sizeof(audioLine),
                     "Audio: NO DISPONIBLE (falta dspfirm.cdc)");

        snprintf(str, sizeof(str),
            "mmz3-3ds  -  fase 0c: audio\n"
            "\n"
            "FPS: %.1f\n"
            "Dibujo CPU (240x160): %.2f ms\n"
            "Copia a textura:      %.2f ms\n"
            "Audio (CPU):          %.2f ms\n"
            "CPU citro2d: %.2f ms   GPU: %.2f ms\n"
            "\n"
            "Escala: %s\n"
            "Filtro: %s\n"
            "%s\n"
            "\n"
            "Cruceta: mover   A: escala   B: filtro\n"
            "X: sonido on/off   Y: tipo de onda\n"
            "L/R: bajar/subir tono   START: salir",
            fps, fillMs, xferMs, audioMs,
            C3D_GetProcessingTime(), C3D_GetDrawingTime(),
            scaleNames[scaleMode],
            linearFilter ? "suave (linear)" : "pixeles nitidos (nearest)",
            audioLine);
        C2D_TextParse(&text, textBuf, str);
        C2D_TextOptimize(&text);
        C2D_DrawText(&text, C2D_WithColor, 8.0f, 8.0f, 0.0f, 0.5f, 0.5f, colText);

        C3D_FrameEnd(0);
    }

    audioExit();
    C2D_TextBufDelete(textBuf);
    C3D_TexDelete(&tex);
    linearFree(gbaFb);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
