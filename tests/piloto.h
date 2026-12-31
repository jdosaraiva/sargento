/* Piloto automático: vai até um bloco pelo caminho mais curto, apertando os
 * botões como uma pessoa. Abre barreiras e espanta bichos só com o jato. */
#ifndef PILOTO_H
#define PILOTO_H

#include "missao.h"

unsigned piloto_comandos(const Missao *m, Ponto alvo);

/* `alvo`, ou uma bateria extra que quase não desvia do caminho até ele. */
Ponto piloto_escala(const Missao *m, Ponto alvo);

#endif
