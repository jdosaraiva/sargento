/* Os mapas das missões, em texto. */
#ifndef MAPAS_DADOS_H
#define MAPAS_DADOS_H

/* Linhas do mapa da missão (1 a N_MISSOES), tantas quanto a altura da tabela;
   NULL se ela ainda não tem mapa. */
const char *const *missao_texto(int numero);

#endif
