/* De uma tela para a outra: revezamento, encerramento e placar.
 * C puro, sem nada do Wii. */
#ifndef FLUXO_H
#define FLUXO_H

#include "partida.h"

typedef enum {
    T_TITULO, T_INICIO, T_JOGO, T_PAUSA, T_TROCA, T_FIM_MISSAO,
    T_GAME_OVER, T_ENCERRAMENTO, T_PLACAR, N_TELAS
} TelaId;

typedef struct {
    TelaId  tela;
    Partida partida;
    int     quem;          /* jogador de quem a tela atual fala */
} Fluxo;

void fluxo_comecar(Fluxo *f, int n_jogadores);

/* O jogador da vez perdeu uma vida (chamar depois de mostrar). */
void fluxo_perdeu(Fluxo *f);

/* O jogador da vez concluiu a missão. */
void fluxo_concluiu(Fluxo *f);

/* Botão 2 nas telas entre um jogo e outro. No game over de 1 jogador, é
   "Continuar". No título, na pausa e no jogo não faz nada. */
void fluxo_confirmar(Fluxo *f);

#endif
