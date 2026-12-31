#include "partida.h"
#include <string.h>

void partida_iniciar(Partida *p, int n_jogadores)
{
    if (n_jogadores < 1) n_jogadores = 1;
    if (n_jogadores > MAX_JOGADORES) n_jogadores = MAX_JOGADORES;

    memset(p, 0, sizeof *p);
    p->n = n_jogadores;
    for (int i = 0; i < p->n; i++) {
        p->jogador[i].vidas = VIDAS_INICIAIS;
        missao_iniciar(&p->jogador[i].missao, 1);
    }
    p->vez = 0;
}

int partida_ainda_joga(const Partida *p, int j)
{
    return j >= 0 && j < p->n && p->jogador[j].vidas > 0 && !p->jogador[j].encerrou;
}

void partida_somar_pontos(Partida *p, int pontos)
{
    if (p->vez >= 0)
        p->jogador[p->vez].pontos += pontos;
}

unsigned partida_avancar(Partida *p, unsigned comandos, int ms)
{
    if (p->vez < 0)
        return 0;
    Missao *m = &p->jogador[p->vez].missao;
    int antes = missao_total(m);
    unsigned eventos = missao_avancar(m, comandos, ms);
    partida_somar_pontos(p, missao_total(m) - antes);
    return eventos;
}

int partida_proxima_missao(Partida *p)
{
    if (p->vez < 0)
        return 0;
    Jogador *j = &p->jogador[p->vez];
    int proxima = missao_seguinte(j->missao.numero);
    j->pessoas += j->missao.n_salvas;
    j->missao.n_salvas = 0;                  /* já contadas */
    if (j->missao.caramelo)
        j->caramelos |= 1u << (j->missao.numero - 1);
    if (!proxima)
        return 0;
    missao_iniciar(&j->missao, proxima);
    return 1;
}

int partida_caramelos(const Jogador *j)
{
    int n = 0;
    for (int i = 0; i < N_MISSOES; i++)
        n += j->caramelos >> i & 1;
    return n;
}

int partida_continuar(Partida *p)
{
    if (p->n != 1 || p->vez >= 0 || p->jogador[0].encerrou)
        return 0;
    p->jogador[0].vidas = VIDAS_INICIAIS;
    p->jogador[0].pontos = 0;
    missao_iniciar(&p->jogador[0].missao, p->jogador[0].missao.numero);
    p->vez = 0;
    return 1;
}

int partida_quantos_jogam(const Partida *p)
{
    int n = 0;
    for (int i = 0; i < p->n; i++)
        n += partida_ainda_joga(p, i);
    return n;
}

/* > 0 se `a` está à frente de `b`, 0 se empatam: pontos, missão, pessoas. */
static int comparar(const Jogador *a, const Jogador *b)
{
    if (a->pontos != b->pontos)
        return a->pontos - b->pontos;
    int fa = a->encerrou ? N_MISSOES + 1 : a->missao.numero;
    int fb = b->encerrou ? N_MISSOES + 1 : b->missao.numero;
    if (fa != fb)
        return fa - fb;
    return a->pessoas + a->missao.n_salvas - b->pessoas - b->missao.n_salvas;
}

static int na_frente_de_todos(const Partida *p, int j)
{
    for (int i = 0; i < p->n; i++)
        if (i != j && comparar(&p->jogador[j], &p->jogador[i]) <= 0)
            return 0;
    return 1;
}

/* Próximo depois do jogador da vez, em ordem circular; ele mesmo por último.
   Se só um ainda joga e já está à frente, a partida acaba. */
static int proximo(Partida *p)
{
    int um_so = p->n > 1 && partida_quantos_jogam(p) == 1;
    for (int k = 1; k <= p->n; k++) {
        int j = (p->vez + k) % p->n;
        if (partida_ainda_joga(p, j))
            return p->vez = um_so && na_frente_de_todos(p, j) ? -1 : j;
    }
    return p->vez = -1;
}

int partida_perder_vida(Partida *p)
{
    if (p->vez < 0)
        return -1;
    if (p->jogador[p->vez].vidas > 0)
        p->jogador[p->vez].vidas--;
    missao_voltar(&p->jogador[p->vez].missao);
    return proximo(p);
}

int partida_encerrar_participacao(Partida *p)
{
    if (p->vez < 0)
        return -1;
    p->jogador[p->vez].encerrou = 1;
    return proximo(p);
}

int partida_passar_vez(Partida *p)
{
    return p->vez < 0 ? -1 : proximo(p);
}

int partida_ranking(const Partida *p, Classificado saida[MAX_JOGADORES])
{
    /* Ordenação por inserção, estável: empatados ficam na ordem dos jogadores. */
    for (int i = 0; i < p->n; i++) {
        int k = i;
        while (k > 0 && comparar(&p->jogador[i], &p->jogador[saida[k - 1].jogador]) > 0) {
            saida[k] = saida[k - 1];
            k--;
        }
        saida[k].jogador = i;
    }

    for (int i = 0; i < p->n; i++) {
        const Jogador *a = &p->jogador[saida[i].jogador];
        if (i > 0) {
            const Jogador *b = &p->jogador[saida[i - 1].jogador];
            if (comparar(a, b) == 0) {
                saida[i].posicao = saida[i - 1].posicao;
                continue;
            }
        }
        saida[i].posicao = i + 1;
    }
    return p->n;
}
