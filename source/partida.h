/* Jogadores, troca de vez e classificação. C puro, sem nada do Wii. */
#ifndef PARTIDA_H
#define PARTIDA_H

#include "config.h"
#include "missao.h"

typedef struct {
    int vidas;
    int pontos;
    Missao missao;         /* só deste jogador: fica como ele deixou */
    int pessoas;           /* salvas nas missões já concluídas */
    unsigned caramelos;    /* um bit por missão concluída com o caramelo */
    int encerrou;          /* encerrou a participação (terminou a última missão) */
} Jogador;

typedef struct {
    Jogador jogador[MAX_JOGADORES];
    int     n;             /* 1 a MAX_JOGADORES */
    int     vez;           /* índice do jogador da vez; -1 = partida acabou */
} Partida;

typedef struct {
    int jogador;           /* índice */
    int posicao;           /* 1 = primeiro; empatados dividem a posição */
} Classificado;

void partida_iniciar(Partida *p, int n_jogadores);

/* Só mexe no jogador da vez. */
void partida_somar_pontos(Partida *p, int pontos);

/* Anda a missão do jogador da vez e soma os pontos dele, com os bônus ao
   concluir. Retorna os eventos da missão. */
unsigned partida_avancar(Partida *p, unsigned comandos, int ms);

/* Missão concluída: guarda os resgates e passa o jogador da vez para a próxima.
   Retorna 0 se era a última. Chamar uma vez só por missão. */
int partida_proxima_missao(Partida *p);

int partida_caramelos(const Jogador *j);     /* quantos, nas missões concluídas */

/* Continuar depois do game over, só com 1 jogador: a missão em que parou
   recomeça do início, com vidas novas e zero pontos. Os caramelos das missões
   concluídas ficam. Retorna 0 se não pode. */
int partida_continuar(Partida *p);

/* A vez do jogador terminou: ele perdeu uma vida (e volta ao lugar do
   último resgate), encerrou a participação ou só passou a vez, ao concluir
   uma missão. Entra o próximo que ainda joga, na ordem 1, 2, 3, 4, pulando quem
   saiu. Se só um ainda joga, continua com ele até ele passar à frente de
   todos: aí ninguém mais o alcança, e a partida acaba. Retorna o novo jogador
   da vez, ou -1 se a partida acabou. */
int partida_perder_vida(Partida *p);
int partida_encerrar_participacao(Partida *p);
int partida_passar_vez(Partida *p);

int partida_ainda_joga(const Partida *p, int jogador);
int partida_quantos_jogam(const Partida *p);

/* Classificação: mais pontos, depois a missão mais alta, depois mais pessoas
   resgatadas; empatados nos três dividem a posição. Retorna quantos foram listados. */
int partida_ranking(const Partida *p, Classificado saida[MAX_JOGADORES]);

#endif
