#include "efeitos.h"
#include "config.h"

#include <math.h>
#include <string.h>

typedef enum { QUADRADA, TRIANGULO, RUIDO } Onda;

typedef struct {
    int  freq_ini, freq_fim;   /* Hz; 0 = silêncio. Se diferentes, desliza. */
    int  ms;
    Onda onda;
    int  decai;                /* 1 = volume cai ao longo da nota (som de "pluck") */
} Nota;

#define FIM { 0, 0, 0, QUADRADA, 0 }

/* Notas usadas: C5 523, D#5 622, E5 659, G5 784, A5 880, C6 1047. */
static const Nota efeitos[N_SONS][6] = {
    [SOM_TROCA]       = { { 784, 784, 120, TRIANGULO, 0 }, { 1047, 1047, 220, TRIANGULO, 0 }, FIM },
    [SOM_MENU]        = { { 1500, 1500, 25, QUADRADA, 0 }, FIM },
    [SOM_CONFIRMAR]   = { { 880, 1320,  80, QUADRADA, 0 }, FIM },
    [SOM_PAUSA]       = { { 1047, 1047, 60, QUADRADA, 0 }, { 0, 0, 40, QUADRADA, 0 },
                          { 784, 784, 60, QUADRADA, 0 }, FIM },
    [SOM_ENTREGA]     = { { 1047, 1047, 60, QUADRADA, 0 }, { 1319, 1319, 60, QUADRADA, 0 },
                          { 1568, 1568, 180, QUADRADA, 1 }, FIM },
    [SOM_GORJETA]     = { { 1047, 1047, 55, QUADRADA, 0 }, { 1319, 1319, 55, QUADRADA, 0 },
                          { 1568, 1568, 55, QUADRADA, 0 }, { 2093, 2093, 90, QUADRADA, 0 },
                          { 2637, 2637, 320, QUADRADA, 1 }, FIM },
    [SOM_JOGOU_PETISCO] = { { 900, 300, 120, TRIANGULO, 0 }, { 6000, 3000, 50, RUIDO, 1 }, FIM },
    [SOM_PEGOU_PETISCO] = { { 660, 660, 60, TRIANGULO, 0 }, { 990, 990, 130, TRIANGULO, 0 }, FIM },
    [SOM_COMEU]       = { { 5200, 2600, 80, RUIDO, 0 }, { 0, 0, 50, RUIDO, 0 }, { 5200, 2600, 80, RUIDO, 0 },
                          { 0, 0, 50, RUIDO, 0 }, { 5200, 2000, 110, RUIDO, 0 }, FIM },
    [SOM_LATIDO]      = { { 380, 760, 35, QUADRADA, 0 }, { 700, 260, 90, QUADRADA, 0 }, { 0, 0, 70, QUADRADA, 0 },
                          { 380, 700, 35, QUADRADA, 0 }, { 640, 220, 110, QUADRADA, 0 }, FIM },
    [SOM_BATIDA]      = { { 5000, 900, 110, RUIDO, 0 }, { 1800, 300, 330, RUIDO, 1 }, FIM },
    [SOM_GASOLINA]    = { { 1175, 1175, 70, QUADRADA, 0 }, { 0, 0, 60, QUADRADA, 0 },
                          { 1175, 1175, 70, QUADRADA, 0 }, FIM },
    [SOM_SEM_GASOLINA] = { { 330, 110, 260, QUADRADA, 0 }, { 150, 60, 380, QUADRADA, 1 }, FIM },
    [SOM_MOTOR]       = { { 100, 100, 160, TRIANGULO, 0 }, FIM },     /* ver gerar_motor */
};

/* 16 ciclos exatos: o fim emenda no começo quando a voz repete. */
static void gerar_motor(int16_t *saida, int total)
{
    enum { CICLOS = 16 };
    for (int i = 0; i < total; i++) {
        int pos = (int)((long)i * CICLOS % total);          /* 0 a total, a cada ciclo */
        double fase = (double)pos / total;
        int forte = (int)((long)i * CICLOS / total) % 2 == 0;   /* dois tempos: "pó-pó" */
        double v = fase < 0.3 ? sin(fase / 0.3 * 3.14159265) : -0.35 * sin((fase - 0.3) / 0.7 * 3.14159265);
        saida[i] = (int16_t)(v * (forte ? 1.0 : 0.6) * SOM_AMPLITUDE);
    }
}

static int amostras_nota(const Nota *n)
{
    return n->ms * SOM_TAXA / 1000;
}

int efeitos_amostras(Som s)
{
    int total = 0;
    if ((int)s < 0 || (int)s >= N_SONS)
        return 0;
    for (const Nota *n = efeitos[s]; n->ms > 0; n++)
        total += amostras_nota(n);
    return (total + 15) / 16 * 16;
}

void efeitos_gerar(Som s, int16_t *saida)
{
    int total = efeitos_amostras(s);
    int pos = 0;
    uint32_t ruido = 0x2545F491u;

    memset(saida, 0, (size_t)total * sizeof *saida);
    if (total == 0)
        return;
    if (s == SOM_MOTOR) {
        gerar_motor(saida, total);
        return;
    }

    for (const Nota *n = efeitos[s]; n->ms > 0; n++) {
        int len = amostras_nota(n);
        int ataque = SOM_TAXA / 1000;                     /* 1 ms */
        int soltura = len / 3;
        if (soltura > SOM_TAXA / 50) soltura = SOM_TAXA / 50;   /* até 20 ms */
        double fase = 0.0;
        int16_t ruido_atual = 0;

        for (int i = 0; i < len; i++, pos++) {
            if (n->freq_ini == 0)
                continue;                                  /* silêncio */

            double t = (double)i / len;
            double freq = n->freq_ini + (n->freq_fim - n->freq_ini) * t;
            double fase_antes = fase;
            fase += freq / SOM_TAXA;
            if (fase >= 1.0) fase -= 1.0;

            double v;
            switch (n->onda) {
            case TRIANGULO:
                v = fase < 0.5 ? 4.0 * fase - 1.0 : 3.0 - 4.0 * fase;
                break;
            case RUIDO:
                if (fase < fase_antes || i == 0) {        /* troca de valor a cada ciclo */
                    ruido ^= ruido << 13; ruido ^= ruido >> 17; ruido ^= ruido << 5;
                    ruido_atual = (int16_t)(ruido & 0xFFFF);
                }
                v = ruido_atual / 32768.0;
                break;
            case QUADRADA:
            default:
                v = fase < 0.5 ? 1.0 : -1.0;
                break;
            }

            /* Envelope: sobe em 1 ms e desce no fim da nota, para não estalar. */
            double env = 1.0;
            if (i < ataque)
                env = (double)i / ataque;
            if (i >= len - soltura)
                env *= (double)(len - 1 - i) / soltura;
            if (n->decai)
                env *= (1.0 - t) * (1.0 - t);

            saida[pos] = (int16_t)(v * env * SOM_AMPLITUDE);
        }
    }
}
