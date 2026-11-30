// mmz3-3ds - Fase 0: base del proyecto
// Dibuja en ambas pantallas, lee botones y táctil, y mide el rendimiento.
// El recuadro de la pantalla superior representa la pantalla de la GBA (240x160).

#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>

#define TOP_W 400
#define TOP_H 240

// Pantalla de la GBA centrada en la pantalla superior
#define GBA_W 240
#define GBA_H 160
#define GBA_X ((TOP_W - GBA_W) / 2)
#define GBA_Y ((TOP_H - GBA_H) / 2)

int main(void)
{
    // Inicializar video
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    // Texto (usa la fuente del sistema)
    C2D_TextBuf textBuf = C2D_TextBufNew(1024);
    C2D_Text text;
    char str[256];

    // Colores
    u32 colBgTop  = C2D_Color32(0x08, 0x08, 0x10, 0xFF);
    u32 colGba    = C2D_Color32(0x20, 0x30, 0x60, 0xFF);
    u32 colPlayer = C2D_Color32(0xE0, 0x30, 0x30, 0xFF);
    u32 colBgBot  = C2D_Color32(0x10, 0x10, 0x18, 0xFF);
    u32 colText   = C2D_Color32(0xFF, 0xFF, 0xFF, 0xFF);
    u32 colTouch  = C2D_Color32(0x30, 0xE0, 0x60, 0xFF);

    // "Jugador": un cuadrado que se mueve dentro de la pantalla GBA
    const float size = 16.0f;
    const float speed = 2.0f;
    float px = GBA_X + (GBA_W - size) / 2;
    float py = GBA_Y + (GBA_H - size) / 2;

    // Medición de FPS
    u64 lastTime = osGetTime();
    int frames = 0;
    float fps = 0.0f;

    bool touching = false;
    touchPosition touch = {0};

    while (aptMainLoop())
    {
        // --- Entrada ---
        hidScanInput();
        u32 kDown = hidKeysDown();
        u32 kHeld = hidKeysHeld();

        if (kDown & KEY_START)
            break;

        if (kHeld & KEY_LEFT)  px -= speed;
        if (kHeld & KEY_RIGHT) px += speed;
        if (kHeld & KEY_UP)    py -= speed;
        if (kHeld & KEY_DOWN)  py += speed;

        // Mantener al jugador dentro de la pantalla GBA
        if (px < GBA_X) px = GBA_X;
        if (py < GBA_Y) py = GBA_Y;
        if (px > GBA_X + GBA_W - size) px = GBA_X + GBA_W - size;
        if (py > GBA_Y + GBA_H - size) py = GBA_Y + GBA_H - size;

        touching = (kHeld & KEY_TOUCH) != 0;
        if (touching)
            hidTouchRead(&touch);

        // --- FPS (se actualiza una vez por segundo) ---
        frames++;
        u64 now = osGetTime();
        if (now - lastTime >= 1000)
        {
            fps = frames * 1000.0f / (float)(now - lastTime);
            frames = 0;
            lastTime = now;
        }

        // --- Dibujo ---
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        // Pantalla superior: área GBA + jugador
        C2D_TargetClear(top, colBgTop);
        C2D_SceneBegin(top);
        C2D_DrawRectSolid(GBA_X, GBA_Y, 0.0f, GBA_W, GBA_H, colGba);
        C2D_DrawRectSolid(px, py, 0.0f, size, size, colPlayer);

        // Pantalla inferior: información de depuración
        C2D_TargetClear(bot, colBgBot);
        C2D_SceneBegin(bot);

        C2D_TextBufClear(textBuf);
        snprintf(str, sizeof(str),
            "mmz3-3ds  -  fase 0\n"
            "FPS: %.1f\n"
            "CPU: %.2f ms   GPU: %.2f ms\n"
            "Jugador: %d, %d\n"
            "Tactil: %s %d, %d\n"
            "\n"
            "Cruceta: mover   START: salir",
            fps,
            C3D_GetProcessingTime(), C3D_GetDrawingTime(),
            (int)(px - GBA_X), (int)(py - GBA_Y),
            touching ? "si" : "no", touch.px, touch.py);
        C2D_TextParse(&text, textBuf, str);
        C2D_TextOptimize(&text);
        C2D_DrawText(&text, C2D_WithColor, 8.0f, 8.0f, 0.0f, 0.55f, 0.55f, colText);

        if (touching)
            C2D_DrawRectSolid(touch.px - 3, touch.py - 3, 0.0f, 6, 6, colTouch);

        C3D_FrameEnd(0);
    }

    // Liberar recursos
    C2D_TextBufDelete(textBuf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
