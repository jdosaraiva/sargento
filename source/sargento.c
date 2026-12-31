#include "sargento.h"

#include <stdlib.h>
#include <string.h>

const Voo VOO = AJUSTE_VOO;

void sargento_iniciar(Sargento *s, Ponto b)
{
    memset(s, 0, sizeof *s);
    s->x = b.x * BLOCO_PARTES + (BLOCO_PARTES - SARGENTO_L) / 2;
    s->y = (b.y + 1) * BLOCO_PARTES - SARGENTO_A;
    s->olha = 1;
    s->no_chao = 1;
}

static int livre(const Mapa *m, int x, int y)
{
    int x1 = (x + SARGENTO_L - 1) / BLOCO_PARTES, y1 = (y + SARGENTO_A - 1) / BLOCO_PARTES;
    if (x < 0 || y < 0)
        return 0;
    for (int by = y / BLOCO_PARTES; by <= y1; by++)
        for (int bx = x / BLOCO_PARTES; bx <= x1; bx++)
            if (mapa_solido(m, bx, by))
                return 0;
    return 1;
}

static int limitar(int v, int maximo)
{
    return v > maximo ? maximo : v < -maximo ? -maximo : v;
}

/* Leva `v` até `alvo`, no máximo `quanto` por vez. */
static int chegar(int v, int alvo, int quanto)
{
    return v + limitar(alvo - v, quanto);
}

/* Bateu só com a pontinha numa quina? Então desvia para o lado livre, aos
   poucos, em vez de parar. `pos` é a posição no eixo do desvio. Retorna o
   desvio deste passo, ou 0. */
static int desvio(int pos, int tamanho, int tolerancia, int ritmo)
{
    int volta = BLOCO_PARTES - pos % BLOCO_PARTES;            /* até o bloco seguinte */
    int sobra = (pos + tamanho) % BLOCO_PARTES;               /* dentro do último bloco */
    if (pos / BLOCO_PARTES == (pos + tamanho - 1) / BLOCO_PARTES)
        return 0;                                             /* cabe num bloco: não é quina */
    if (sobra > 0 && sobra <= tolerancia && sobra <= volta)
        return -(sobra < ritmo ? sobra : ritmo);
    if (volta <= tolerancia)
        return volta < ritmo ? volta : ritmo;
    return 0;
}

/* O desvio serve se, já no lugar certo, ele passaria. */
static int passa_depois(const Mapa *m, int x, int y, int dx, int dy, int horizontal)
{
    int *eixo = horizontal ? &y : &x, tam = horizontal ? SARGENTO_A : SARGENTO_L;
    int d = desvio(*eixo, tam, BLOCO_PARTES, BLOCO_PARTES);
    *eixo += d;
    return livre(m, x, y) && livre(m, x + dx, y + dy);
}

/* Anda num eixo, em pedaços menores que meio bloco: não atravessa parede em
   velocidade nenhuma. */
static void mover(Sargento *s, const Mapa *m, int horizontal, int tolerancia)
{
    int *pos = horizontal ? &s->x : &s->y, *vel = horizontal ? &s->vx : &s->vy;
    int *outro = horizontal ? &s->y : &s->x, *vel_outro = horizontal ? &s->vy : &s->vx;
    const int tam = horizontal ? SARGENTO_L : SARGENTO_A, sinal = *vel < 0 ? -1 : 1;

    for (int falta = abs(*vel); falta > 0; ) {
        int d = (falta < BLOCO_PARTES / 2 ? falta : BLOCO_PARTES / 2) * sinal;
        falta -= abs(d);
        *pos += d;
        if (livre(m, s->x, s->y))
            continue;
        *pos -= d;

        int lado = desvio(*outro, horizontal ? SARGENTO_A : SARGENTO_L, tolerancia, abs(d));
        if (lado && passa_depois(m, s->x, s->y, horizontal ? d : 0, horizontal ? 0 : d, horizontal)) {
            *outro += lado;
            if (livre(m, s->x, s->y)) {
                if (*vel_outro * lado < 0)   /* senão, a queda o poria de volta na quina */
                    *vel_outro = 0;
                *pos += d;
                if (!livre(m, s->x, s->y))
                    *pos -= d;               /* mantém a velocidade: passa num dos próximos passos */
                return;
            }
            *outro -= lado;
        }
        /* Encosta na parede. */
        if (sinal > 0) *pos = (*pos + tam + BLOCO_PARTES - 1) / BLOCO_PARTES * BLOCO_PARTES - tam;
        else           *pos = *pos / BLOCO_PARTES * BLOCO_PARTES;
        *vel = 0;
        return;
    }
}

void sargento_passo(Sargento *s, const Mapa *m, unsigned c)
{
    const Voo *v = &VOO;
    const int tolerancia = BLOCO_PARTES / 100 * v->quina_pct;
    int lado = !!(c & CMD_DIREITA) - !!(c & CMD_ESQUERDA);

    if (lado)
        s->olha = lado;
    s->vx = chegar(s->vx, lado * VEL_ANDAR,
                   lado ? (s->no_chao ? v->chao_acelera : v->ar_acelera)
                        : (s->no_chao ? v->chao_freia : v->ar_freia));

    s->propulsor = !!(c & CMD_CIMA);
    if (s->propulsor && s->no_chao)
        s->ligando++;                        /* o propulsor demora a tirar ele do chão */
    else if (!s->propulsor)
        s->ligando = 0;
    if (s->propulsor && (!s->no_chao || s->ligando > v->demora_ms * PASSOS_S / 1000))
        s->vy = chegar(s->vy, -VEL_SUBIR, v->propulsor);
    else
        s->vy = chegar(s->vy, VEL_CAIR, c & CMD_BAIXO ? v->mergulho : v->queda);

    mover(s, m, 1, tolerancia);
    /* Na queda, só desvia da quina com "para baixo": senão, escorregaria da
       beirada ao ficar parado nela. */
    mover(s, m, 0, s->vy > 0 && !(c & CMD_BAIXO) ? 0 : tolerancia);
    s->no_chao = s->vy >= 0 && !livre(m, s->x, s->y + 1);
    if (!s->no_chao)
        s->ligando = 0;
}

Ponto sargento_bloco(const Sargento *s)
{
    return (Ponto){ (s->x + SARGENTO_L / 2) / BLOCO_PARTES, (s->y + SARGENTO_A / 2) / BLOCO_PARTES };
}

int sargento_toca(const Sargento *s, Ponto b)
{
    return s->x < (b.x + 1) * BLOCO_PARTES && s->x + SARGENTO_L > b.x * BLOCO_PARTES &&
           s->y < (b.y + 1) * BLOCO_PARTES && s->y + SARGENTO_A > b.y * BLOCO_PARTES;
}
