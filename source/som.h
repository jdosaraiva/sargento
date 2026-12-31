/* Toca os efeitos e a música no Wii.
 *
 * O jogo mistura tudo em mistura.c e a aesnd toca UMA voz contínua. Com
 * várias vozes e notas agendadas pela aesnd, o som saía com buracos: o
 * programa dela no DSP não arruma a pilha ao fim de um atraso. */
#ifndef SOM_H
#define SOM_H

#include "efeitos.h"
#include "musica.h"

void som_iniciar(void);     /* gera todos os sons uma vez e liga o áudio */

/* Chamar em todo quadro. Mistura o que falta; antes de cada parte de
   SOM_PARTE_MS, chama `antes`, que põe as notas que começam nela. */
void som_atualizar(void (*antes)(int ms));

void som_tocar(Som s);      /* não espera: toca por cima do que já está tocando */
void som_nota(const EventoMusica *e);
void som_calar_musica(void);

typedef enum { MOTOR_DESLIGADO, MOTOR_PARADO, MOTOR_ANDANDO } EstadoMotor;
void som_motor(EstadoMotor e);      /* pode chamar em todo quadro */

void som_encerrar(void);

#endif
