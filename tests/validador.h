/* Confere se o mapa de uma missão segue as regras da especificação. */
#ifndef VALIDADOR_H
#define VALIDADOR_H

#include "missao.h"

/* NULL = tudo certo; senão, o defeito. */
const char *validar_mapa(const Mapa *m, const DadosMissao *d);

#endif
