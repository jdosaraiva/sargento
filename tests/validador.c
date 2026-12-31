#include "validador.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Barreira só abre com o jato, que sai para os lados: ela precisa ser alcançada
   pela esquerda ou pela direita. Repete até nada mais abrir. */
const char *validar_mapa(const Mapa *m, const DadosMissao *d)
{
    static char erro[96];
    static uint8_t chega[MAPA_A_MAX][MAPA_L];

    if (m->altura != d->altura)          return "altura diferente da tabela";
    if (m->n_inicios != 1)               return "precisa de um começo";
    if (m->n_pessoas != d->pessoas)      return "número de pessoas diferente da tabela";
    if (m->n_caramelos != 1)             return "precisa de um caramelo";
    if (m->n_extras < 1)                 return "precisa de 1 a 3 baterias extras";
    for (int y = 0; y < m->altura; y++)
        for (int x = 0; x < MAPA_L; x++)
            if ((x == 0 || y == 0 || x == MAPA_L - 1 || y == m->altura - 1) &&
                (!mapa_solido(m, x, y) || mapa_celula(m, x, y) == CEL_BARREIRA)) {
                snprintf(erro, sizeof erro, "borda aberta em (%d,%d)", x, y);
                return erro;
            }

    memset(chega, 0, sizeof chega);
    chega[m->inicio.y][m->inicio.x] = 1;
    for (int mudou = 1; mudou; ) {
        mudou = 0;
        for (int y = 1; y < m->altura - 1; y++)
            for (int x = 1; x < MAPA_L - 1; x++) {
                int lados = chega[y][x - 1] || chega[y][x + 1];
                int abre = mapa_celula(m, x, y) == CEL_BARREIRA ? lados
                         : !mapa_solido(m, x, y) && (lados || chega[y - 1][x] || chega[y + 1][x]);
                if (abre && !chega[y][x])
                    mudou = chega[y][x] = 1;
            }
    }
    for (int y = 0; y < m->altura; y++)
        for (int x = 0; x < MAPA_L; x++)
            if ((!mapa_solido(m, x, y) || mapa_celula(m, x, y) == CEL_BARREIRA) && !chega[y][x]) {
                snprintf(erro, sizeof erro, "lugar inalcançável em (%d,%d)", x, y);
                return erro;
            }
    static Missao mi;                    /* os trechos dos bichos, como no jogo */
    int numero = 1;
    while (numero < N_MISSOES && missao_dados(numero) != d) numero++;
    Ponto em_pe[MAX_PESSOAS + 2] = { m->inicio, m->caramelo };
    memcpy(em_pe + 2, m->pessoa, sizeof m->pessoa);
    for (int i = 0; i < 2 + m->n_pessoas; i++)
        if (!mapa_solido(m, em_pe[i].x, em_pe[i].y + 1))
            return "começo, pessoa ou caramelo sem chão";
    missao_preparar(&mi, numero, m);
    for (int i = 0; i < mi.n_bichos; i++) {
        const Bicho *b = &mi.bicho[i];
        int e = b->min / BLOCO_PARTES, f = (b->max + BICHO_L - 1) / BLOCO_PARTES, y = m->bicho[i].y;
        if (b->tipo == ESCORPIAO && !mapa_solido(m, m->bicho[i].x, y + 1))
            return "escorpião sem chão";
        if (f - e < 2)
            return "bicho sem espaço para andar";
        for (int k = 0; k < 2 + m->n_pessoas; k++) {
            int dx = em_pe[k].x < e ? e - em_pe[k].x : em_pe[k].x > f ? em_pe[k].x - f : 0, dy = abs(em_pe[k].y - y);
            if ((dx > dy ? dx : dy) < PERIGO_LONGE) {
                snprintf(erro, sizeof erro, "bicho (%d,%d) perto de um ponto de volta", m->bicho[i].x, y);
                return erro;
            }
        }
    }
    return NULL;
}
