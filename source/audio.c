// audio.c - salida de sonido con ndsp y generador de tonos de prueba

#include "audio.h"
#include <string.h>

#define CHANNEL         0
#define NUM_BUFS        4      // buffers en cola (mas = menos cortes, mas latencia)
#define SAMPLES_PER_BUF 560    // ~1 cuadro de audio a 32768 Hz (546 muestras)
#define AMPLITUDE       3000   // volumen bajo para no reventar los oidos

static ndspWaveBuf waveBufs[NUM_BUFS];
static s16* bufferData = NULL;

static bool  ready   = false;
static bool  enabled = true;
static float freq    = 440.0f;   // La (A4)
static float phase   = 0.0f;     // posicion dentro de la onda, de 0 a 1
static int   wave    = 0;

static const char* waveNames[] = { "cuadrada (como la GBA)", "triangular" };
#define NUM_WAVES 2

// Genera n muestras estereo (izquierda, derecha, izquierda, derecha...)
static void fillBuffer(s16* out, int n)
{
    float step = freq / AUDIO_SAMPLE_RATE;

    for (int i = 0; i < n; i++)
    {
        s16 s = 0;
        if (enabled)
        {
            if (wave == 0)
                s = (phase < 0.5f) ? AMPLITUDE : -AMPLITUDE;
            else
                s = (s16)(AMPLITUDE * ((phase < 0.5f) ? (4.0f * phase - 1.0f)
                                                      : (3.0f - 4.0f * phase)));
        }
        out[2 * i]     = s;
        out[2 * i + 1] = s;

        phase += step;
        if (phase >= 1.0f)
            phase -= 1.0f;
    }
}

bool audioInit(void)
{
    if (R_FAILED(ndspInit()))
        return false;

    ndspSetOutputMode(NDSP_OUTPUT_STEREO);

    ndspChnReset(CHANNEL);
    ndspChnSetInterp(CHANNEL, NDSP_INTERP_LINEAR);
    ndspChnSetRate(CHANNEL, AUDIO_SAMPLE_RATE);
    ndspChnSetFormat(CHANNEL, NDSP_FORMAT_STEREO_PCM16);

    float mix[12] = { 0 };
    mix[0] = 1.0f;   // izquierda
    mix[1] = 1.0f;   // derecha
    ndspChnSetMix(CHANNEL, mix);

    // Memoria lineal: el DSP solo puede leer de ahi
    bufferData = (s16*)linearAlloc(NUM_BUFS * SAMPLES_PER_BUF * 2 * sizeof(s16));
    if (!bufferData)
    {
        ndspExit();
        return false;
    }

    memset(waveBufs, 0, sizeof(waveBufs));
    for (int i = 0; i < NUM_BUFS; i++)
    {
        waveBufs[i].data_vaddr = bufferData + i * SAMPLES_PER_BUF * 2;
        waveBufs[i].nsamples   = SAMPLES_PER_BUF;
    }

    ready = true;
    return true;
}

void audioExit(void)
{
    if (!ready)
        return;

    ndspChnReset(CHANNEL);
    ndspExit();
    linearFree(bufferData);
    bufferData = NULL;
    ready = false;
}

int audioUpdate(void)
{
    if (!ready)
        return 0;

    int filled = 0;
    for (int i = 0; i < NUM_BUFS; i++)
    {
        ndspWaveBuf* buf = &waveBufs[i];
        if (buf->status == NDSP_WBUF_FREE || buf->status == NDSP_WBUF_DONE)
        {
            s16* data = (s16*)buf->data_vaddr;
            fillBuffer(data, SAMPLES_PER_BUF);
            DSP_FlushDataCache(data, SAMPLES_PER_BUF * 2 * sizeof(s16));
            ndspChnWaveBufAdd(CHANNEL, buf);
            filled++;
        }
    }
    return filled;
}

void  audioSetEnabled(bool e)     { enabled = e; }
bool  audioIsEnabled(void)        { return enabled; }
void  audioSetFrequency(float hz) { freq = hz; }
float audioGetFrequency(void)     { return freq; }
void  audioNextWave(void)         { wave = (wave + 1) % NUM_WAVES; }
const char* audioGetWaveName(void){ return waveNames[wave]; }
