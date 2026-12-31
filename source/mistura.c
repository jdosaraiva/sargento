#include "mistura.h"

typedef struct {
    const int16_t *som;                /* NULL = calada */
    int      amostras, volume, atraso, repete;
    int      pos;
    uint32_t fracao, passo;            /* em 65536 avos de amostra */
} Voz;

static Voz vozes[MISTURA_VOZES];

void mistura_tocar(int voz, const int16_t *som, int amostras, int volume,
                   uint32_t passo, int atraso, int repete)
{
    if (voz < 0 || voz >= MISTURA_VOZES)
        return;
    vozes[voz] = (Voz){ amostras > 0 ? som : 0, amostras, volume, atraso > 0 ? atraso : 0, repete, 0, 0, passo };
}

void mistura_passo(int voz, uint32_t passo)
{
    if (voz >= 0 && voz < MISTURA_VOZES)
        vozes[voz].passo = passo;
}

void mistura_parar(int voz)
{
    if (voz >= 0 && voz < MISTURA_VOZES)
        vozes[voz].som = 0;
}

void mistura_gerar(int16_t *saida, int n)
{
    for (int i = 0; i < n; i++) {
        int32_t soma = 0;
        for (int k = 0; k < MISTURA_VOZES; k++) {
            Voz *v = &vozes[k];
            if (!v->som)
                continue;
            if (v->atraso > 0) {
                v->atraso--;
                continue;
            }
            soma += v->som[v->pos] * v->volume / 256;
            v->fracao += v->passo;
            v->pos += (int)(v->fracao >> 16);
            v->fracao &= 0xFFFF;
            if (v->pos >= v->amostras) {
                if (v->repete) v->pos %= v->amostras;
                else           v->som = 0;
            }
        }
        saida[i] = (int16_t)(soma > 32767 ? 32767 : soma < -32768 ? -32768 : soma);
    }
}
