/* O movimento do sargento. C puro, sem nada do Wii.
 *
 * Um passo vale sempre 1/60 s. Um bloco tem 6.000 partes: assim, uma
 * velocidade em centésimos de bloco por segundo é também o número de partes
 * que ele anda em um passo, e a conta é exata. */
#ifndef SARGENTO_H
#define SARGENTO_H

#include "mapa.h"

#define BLOCO_PARTES   (100 * PASSOS_S)
#define SARGENTO_L     (BLOCO_PARTES / 100 * SARGENTO_L_PCT)
#define SARGENTO_A     (BLOCO_PARTES / 100 * SARGENTO_A_PCT)

/* Ver AJUSTE_VOO, em config.h. */
typedef struct {
    int chao_acelera, chao_freia, ar_acelera, ar_freia;
    int propulsor, queda, mergulho;
    int demora_ms;
    int quina_pct;
} Voo;

/* O que o jogador segura. */
typedef enum { CMD_ESQUERDA = 1, CMD_DIREITA = 2, CMD_CIMA = 4, CMD_BAIXO = 8, CMD_JATO = 16 } Comando;

typedef struct {
    int x, y;              /* canto superior esquerdo, em partes de bloco */
    int vx, vy;            /* partes por passo; positivo = direita e baixo */
    int no_chao;
    int olha;              /* -1 esquerda, 1 direita */
    int ligando;           /* passos com o propulsor ligado, ainda no chão */
    int propulsor;         /* 1 = ligado neste passo */
} Sargento;

void  sargento_iniciar(Sargento *s, Ponto bloco);      /* em pé no bloco */
void  sargento_passo(Sargento *s, const Mapa *m, unsigned comandos);
Ponto sargento_bloco(const Sargento *s);               /* onde está o centro dele */
extern const Voo VOO;
int   sargento_toca(const Sargento *s, Ponto bloco);

#endif
