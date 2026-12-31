/* Efeitos sonoros gerados em código: só sequências de notas viram amostras.
 * C puro, sem nada do Wii: compila e é testado no PC. */
#ifndef EFEITOS_H
#define EFEITOS_H

#include <stdint.h>

typedef enum {
    SOM_TROCA,
    SOM_MENU,
    SOM_CONFIRMAR,
    SOM_PAUSA,
    SOM_ENTREGA,
    SOM_GORJETA,
    SOM_JOGOU_PETISCO,
    SOM_PEGOU_PETISCO,
    SOM_COMEU,
    SOM_LATIDO,
    SOM_BATIDA,
    SOM_GASOLINA,          /* acabando */
    SOM_SEM_GASOLINA,
    SOM_MOTOR,             /* um pedaço que se repete sem emenda */
    N_SONS
} Som;

/* Quantas amostras de 16 bits o efeito ocupa (múltiplo de 16, ou seja,
   de 32 bytes, como o áudio do Wii exige). */
int efeitos_amostras(Som s);

/* Gera o efeito em `saida`, mono, 16 bits, SOM_TAXA amostras por segundo,
   na ordem de bytes da máquina. `saida` precisa ter efeitos_amostras(s) posições. */
void efeitos_gerar(Som s, int16_t *saida);

#endif
