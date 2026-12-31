/* Mistura de sons no código: soma as vozes num fluxo só, contínuo.
 * C puro, só com inteiros, sem nada do Wii: é testado no PC. */
#ifndef MISTURA_H
#define MISTURA_H

#include <stdint.h>

#define MISTURA_VOZES   24
#define MISTURA_NORMAL  65536          /* passo de quem toca na altura gravada */

/* Troca o que a voz tocava. Começa `atraso` amostras depois do ponto atual.
   `volume` de 0 a 256; `passo` maior = mais agudo. */
void mistura_tocar(int voz, const int16_t *som, int amostras, int volume,
                   uint32_t passo, int atraso, int repete);
void mistura_passo(int voz, uint32_t passo);
void mistura_parar(int voz);

/* Gera as próximas `n` amostras. */
void mistura_gerar(int16_t *saida, int n);

#endif
