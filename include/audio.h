// audio.h - salida de sonido con el DSP de la 3DS (ndsp)
//
// Funciona como funcionara el port: la CPU genera muestras PCM de 16 bits
// en estereo y las entrega en pequenos buffers que el DSP va reproduciendo.
// Por ahora las muestras salen de un generador de tonos de prueba.

#pragma once

#include <3ds.h>

// Frecuencia de muestreo tipica de la GBA
#define AUDIO_SAMPLE_RATE 32768

// Inicia el DSP. Devuelve false si no hay audio
// (en la 3DS real falta SD:/3ds/dspfirm.cdc).
bool audioInit(void);
void audioExit(void);

// Rellena los buffers que el DSP ya termino de reproducir.
// Llamar una vez por cuadro. Devuelve cuantos buffers relleno.
int audioUpdate(void);

void  audioSetEnabled(bool enabled);
bool  audioIsEnabled(void);
void  audioSetFrequency(float hz);
float audioGetFrequency(void);
void  audioNextWave(void);
const char* audioGetWaveName(void);
