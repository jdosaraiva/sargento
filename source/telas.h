/* As telas do jogo: o que aparece e o que cada botão faz.
 * Só fala com o aparelho por tela.h, controle.h e som.h: nada do Wii aqui. */
#ifndef TELAS_H
#define TELAS_H

#include "fluxo.h"

typedef struct {
    Fluxo       fluxo;
    int         jogadores;     /* escolhidos no título */
    int         recorde;
    int         tempo_ms;      /* há quanto tempo a tela atual apareceu */
    int         cena_ms;       /* o que falta da cena de vida perdida ou de missão concluída */
    int         jato_solto;    /* 0 = o 2 que confirmou ainda está embaixo: não é jato */
    const char *recado;        /* recado curto sobre o mapa */
    int         recado_ms;
} Telas;

void telas_iniciar(Telas *t, int recorde);

/* Um quadro: usa os botões que acabaram de ser apertados e desenha. */
void telas_quadro(Telas *t, unsigned apertou, int dt);

const char *telas_nome(TelaId tela);      /* para o diário */

#endif
