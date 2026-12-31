/* Recorde num arquivo de texto pequeno, com soma de conferência.
 * Só usa a biblioteca padrão do C: é testado no PC com arquivos de verdade. */
#ifndef RECORDE_H
#define RECORDE_H

#define RECORDE_MAX 99999999

/* Sem cartão, sem arquivo ou com arquivo estragado, retorna 0. */
int recorde_ler(const char *arquivo);

/* Grava ao lado, confere e só então troca: se faltar luz no meio, sobra o
   antigo ou o novo inteiro. Retorna 1 se deu certo. */
int recorde_gravar(const char *arquivo, int pontos);

#endif
