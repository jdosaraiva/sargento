/* Mapa de uma missão: leitura do texto e consultas. C puro, sem nada do Wii.
 * Cada jogador tem a sua cópia, porque as barreiras abertas ficam nela. */
#ifndef MAPA_H
#define MAPA_H

#include <stdint.h>
#include "config.h"

typedef struct { int x, y; } Ponto;

typedef enum {
    CEL_AR, CEL_BARREIRA_ABERTA,                     /* dá para passar */
    CEL_TERRA, CEL_TIJOLO, CEL_CONCRETO, CEL_BARREIRA   /* não dá */
} Celula;

typedef enum { ESCORPIAO, MORCEGO } TipoBicho;

/* Blocos de barreira empilhados valem por uma só: abrem juntos. */
typedef struct { int x, y, n; } Barreira;

typedef struct {
    int     altura;                      /* em blocos */
    uint8_t celula[MAPA_A_MAX][MAPA_L];
    Ponto   inicio;
    int     n_inicios;                   /* o certo é 1 */
    Ponto   pessoa[MAX_PESSOAS];
    int     n_pessoas;
    Ponto   caramelo;
    int     n_caramelos;                 /* o certo é 1 */
    Ponto   extra[MAX_EXTRAS];
    int     n_extras;
    Ponto   bicho[MAX_BICHOS];
    TipoBicho tipo_bicho[MAX_BICHOS];
    int     n_bichos;
    Barreira barreira[MAX_BARREIRAS];
    int     n_barreiras;
} Mapa;

/* Lê `altura` linhas de MAPA_L caracteres:
 *   . ar   # terra   T tijolo   D concreto   = barreira
 *   S começo   P pessoa   C caramelo   B bateria extra
 *   E escorpião   M morcego
 * Retorna 0, ou -1 se o texto está errado. */
int mapa_ler(Mapa *m, const char *const *linhas, int altura);

Celula mapa_celula(const Mapa *m, int x, int y);     /* fora do mapa = terra */
int    mapa_solido(const Mapa *m, int x, int y);
int    mapa_qual_barreira(const Mapa *m, int x, int y);   /* -1 = nenhuma ali */
void   mapa_abrir_barreira(Mapa *m, int i);

#endif
