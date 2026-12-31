/* Desenho do jogo: mapa, sargento e painel. Só usa tela.h. */
#ifndef DESENHO_H
#define DESENHO_H

#include <stdint.h>
#include "missao.h"

/* O sargento de lado, com o canto em (x, y) da tela e `ponto` pixels por ponto
   (11 x 10 pontos). `olha`: 1 direita, -1 esquerda. */
void desenho_sargento(int x, int y, int ponto, int olha, int voando, uint32_t capacete, int tempo_ms);

/* O que o painel mostra além da missão. */
typedef struct {
    int      jogador;                  /* 1 a 4; 0 = joga sozinho, sem mostrar */
    uint32_t capacete;
    int      vidas, pontos, recorde;
} Painel;

/* `aviso` aparece sobre o mapa, perto do topo; NULL = nenhum. */
void desenho_jogo(const Missao *m, const Painel *p, int tempo_ms, const char *aviso);

#endif
