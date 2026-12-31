#include "piloto.h"

#include <stdlib.h>
#include <string.h>

enum { FILA = MAPA_A_MAX * MAPA_L + 1, CUSTO_BARREIRA = 20, LONGE = 1 << 28 };

static int dist[MAPA_A_MAX][MAPA_L];
static const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };

static int passa(const Mapa *m, int x, int y)
{
    return !mapa_solido(m, x, y) || mapa_celula(m, x, y) == CEL_BARREIRA;
}

/* Custo de entrar no bloco; barreira fechada só pelos lados. */
static int custo(const Mapa *m, int x, int y, int k)
{
    if (mapa_celula(m, x, y) != CEL_BARREIRA) return 1;
    return k < 2 ? 1 + CUSTO_BARREIRA : LONGE;
}

static void distancias(const Mapa *m, Ponto alvo)
{
    static Ponto fila[FILA];
    static char na_fila[MAPA_A_MAX][MAPA_L];
    int ini = 0, fim = 0;
    for (int y = 0; y < MAPA_A_MAX; y++)
        for (int x = 0; x < MAPA_L; x++) dist[y][x] = LONGE;
    memset(na_fila, 0, sizeof na_fila);
    dist[alvo.y][alvo.x] = 0;
    fila[fim++] = alvo;
    while (ini != fim) {
        Ponto p = fila[ini];
        ini = (ini + 1) % FILA;
        na_fila[p.y][p.x] = 0;
        for (int k = 0; k < 4; k++) {
            int x = p.x + dx[k], y = p.y + dy[k], c = custo(m, p.x, p.y, k);
            if (!passa(m, x, y) || c >= LONGE || dist[p.y][p.x] + c >= dist[y][x]) continue;
            dist[y][x] = dist[p.y][p.x] + c;
            if (!na_fila[y][x]) { na_fila[y][x] = 1; fila[fim] = (Ponto){ x, y }; fim = (fim + 1) % FILA; }
        }
    }
}

Ponto piloto_escala(const Missao *mi, Ponto alvo)
{
    enum { DESVIO = 14 };                            /* blocos a mais, ida e volta */
    const Ponto b = sargento_bloco(&mi->sargento);
    const Mapa *m = &mi->mapa;
    int ate_o_fim[MAX_EXTRAS], direto, melhor = LONGE;
    Ponto escolha = alvo;
    distancias(m, alvo);
    direto = dist[b.y][b.x];
    for (int i = 0; i < m->n_extras; i++) ate_o_fim[i] = dist[m->extra[i].y][m->extra[i].x];
    for (int i = 0; i < m->n_extras; i++) {
        if (mi->pegou[i]) continue;
        distancias(m, m->extra[i]);
        int ida = dist[b.y][b.x];
        if (ida + ate_o_fim[i] <= direto + DESVIO && ida < melhor) { melhor = ida; escolha = m->extra[i]; }
    }
    return escolha;
}

unsigned piloto_comandos(const Missao *mi, Ponto alvo)
{
    const Mapa *m = &mi->mapa;
    const Sargento *s = &mi->sargento;
    const Ponto b = sargento_bloco(s);
    const int meio_x = s->x + SARGENTO_L / 2, meio_y = s->y + SARGENTO_A / 2;
    const int chao = (b.y + 1) * BLOCO_PARTES;
    /* Onde ele consegue parar, contando a inércia. */
    const int cx = meio_x + s->vx * 6 + s->vx * abs(s->vx) / (2 * VOO.ar_acelera), meio = b.x * BLOCO_PARTES + BLOCO_PARTES / 2;
    const int pe = s->y + SARGENTO_A + s->vy * 6 + (s->vy > 0 ? s->vy * s->vy / (2 * VOO.propulsor) : 0);
    const unsigned pairar = !s->no_chao && pe > chao ? CMD_CIMA : 0;
    unsigned c = 0;

    distancias(m, alvo);
    int dir = -1, melhor = dist[b.y][b.x];
    for (int k = 0; k < 4; k++) {
        int x = b.x + dx[k], y = b.y + dy[k];
        if (!passa(m, x, y) || dist[y][x] >= LONGE) continue;
        int d = dist[y][x] + custo(m, x, y, k) - 1;
        if (d < melhor) { melhor = d; dir = k; }
    }

    for (int i = 0; i < mi->n_bichos; i++) {
        const Bicho *q = &mi->bicho[i];
        int ddx = q->x + BICHO_L / 2 - meio_x, ddy = q->y + BICHO_A / 2 - meio_y;
        if (q->espantado) continue;
        if (abs(ddy) < BLOCO_PARTES && abs(ddx) < 5 * BLOCO_PARTES) {          /* na mesma altura: jato */
            int lado = ddx > 0 ? 1 : -1, livre = 1;
            for (int x = b.x; x != (q->x + BICHO_L / 2) / BLOCO_PARTES; x += lado) livre &= !mapa_solido(m, x, b.y);
            if (!livre) continue;
            if (s->olha != lado) c |= lado > 0 ? CMD_DIREITA : CMD_ESQUERDA;
            return c | pairar | CMD_JATO;
        }
        /* Embaixo, no caminho da descida: espera ele se afastar. */
        if (dir == 2 && ddy > 0 && ddy < 5 * BLOCO_PARTES && abs(ddx) < 5 * BLOCO_PARTES / 2) {
            int livre = 1;
            for (int y = b.y; y < q->y / BLOCO_PARTES; y++) livre &= !mapa_solido(m, b.x, y);
            if (livre && ddy < 3 * BLOCO_PARTES) return s->vy > -50 ? CMD_CIMA : 0;
            if (livre) return pairar;
        }
    }
    if (dir < 0)
        return 0;
    if (dir < 2) {                                   /* de lado, sem deixar cair */
        c = (dir == 0 ? CMD_DIREITA : CMD_ESQUERDA) | pairar;
        if (mapa_celula(m, b.x + dx[dir], b.y) == CEL_BARREIRA) c |= CMD_JATO;
        return c;
    }
    if (cx < meio - BLOCO_PARTES / 8) c |= CMD_DIREITA;
    if (cx > meio + BLOCO_PARTES / 8) c |= CMD_ESQUERDA;
    if (dir == 3) c |= CMD_CIMA;
    else if (s->vy > VEL_CAIR / 2) c |= CMD_CIMA;    /* desce freando */
    return c;
}
