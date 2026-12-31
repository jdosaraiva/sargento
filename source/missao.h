/* Uma missão de UM jogador: mapa, sargento, bateria, jato, cargas, bichos e
 * resgates. C puro, sem nada do Wii. Cada jogador retoma a sua como deixou. */
#ifndef MISSAO_H
#define MISSAO_H

#include "sargento.h"

typedef struct {
    const char *nome;
    int enchente, altura, pessoas, bateria, agua;
} DadosMissao;

/* O que aconteceu durante missao_avancar (podem vir juntos). */
typedef enum {
    EV_EXTRA         = 1 << 0,         /* pegou uma bateria */
    EV_BATERIA_AVISO = 1 << 1,         /* aos 15, e a cada unidade nos últimos 5 */
    EV_PESSOA        = 1 << 2,
    EV_CARAMELO      = 1 << 3,
    EV_BARREIRA      = 1 << 4,         /* abriu */
    EV_ESPANTOU      = 1 << 5,
    EV_EXPLODIU      = 1 << 6,
    EV_PERDEU        = 1 << 7,         /* perdeu uma vida: parada até missao_voltar */
    EV_CONCLUIDA     = 1 << 8,
} EventoMissao;

typedef enum { CAUSA_NENHUMA, CAUSA_BATERIA, CAUSA_ESCORPIAO, CAUSA_MORCEGO, CAUSA_CARGA } Causa;

typedef enum { CARGA_ARMADA, CARGA_ACABOU, CARGA_NO_AR, CARGA_VITIMA, CARGA_REPETIDA } RespostaCarga;

typedef struct {
    TipoBicho tipo;
    int x, y;              /* canto, em partes de bloco */
    int antes_x;           /* um passo atrás, para desenhar */
    int min, max;          /* o trecho dele */
    int dir;               /* -1 ou 1 */
    int passos;            /* para o bater de asas */
    int espantado;         /* passos desde o susto; 0 = continua no caminho */
} Bicho;

#define BICHO_L (BLOCO_PARTES * 8 / 10)
#define BICHO_A (BLOCO_PARTES / 2)

typedef struct { Ponto bloco; int passos; } Carga;       /* passos até detonar; 0 = livre */

typedef struct {
    int      numero;
    Mapa     mapa;
    Sargento sargento, antes;          /* agora e um passo atrás, para desenhar entre os dois */
    int      resto;                    /* tempo que ainda não deu um passo, em ms x PASSOS_S */
    int      bateria;                  /* unidades x PASSOS_S */
    int      pegou[MAX_EXTRAS];
    int      salva[MAX_PESSOAS];       /* passos desde o resgate; 0 = ainda não */
    int      n_salvas;
    int      caramelo;                 /* idem */
    Ponto    volta;                    /* lugar do último resgate, ou o começo */
    int      protecao;                 /* passos */
    int      jatada[MAX_BARREIRAS];    /* passos de jato que cada barreira já levou */
    int      jateando, jato;           /* jato ligado, e o comprimento em partes */
    int      cargas;                   /* na mão */
    Carga    carga[CARGAS];            /* no chão */
    Ponto    explosao;
    int      explosao_passos;          /* para o desenho */
    int      n_bichos;
    Bicho    bicho[MAX_BICHOS];
    int      pontos;                   /* desta missão, sem os bônus */
    int      bonus_bateria, bonus_cargas;
    Causa    causa;                    /* da vida perdida */
    int      concluida;
} Missao;

const DadosMissao *missao_dados(int numero);
int missao_seguinte(int numero);                     /* a próxima que já tem mapa; 0 = nenhuma */

int missao_iniciar(Missao *m, int numero);           /* 0 = ok; -1 = sem mapa */

void missao_preparar(Missao *m, int numero, const Mapa *mapa);   /* com outro mapa: testes */

/* Anda `ms` milissegundos, em passos de 1/60 s. Retorna os eventos. Concluída
   ou com a vida perdida, só as animações andam. */
unsigned missao_avancar(Missao *m, unsigned comandos, int ms);

RespostaCarga missao_por_carga(Missao *m);           /* só arma com ele no chão */

/* Vida perdida: volta ao lugar do último resgate, de bateria cheia e protegido.
   Resgates, barreiras, cargas gastas, baterias pegas e bichos espantados ficam. */
void missao_voltar(Missao *m);

int missao_total(const Missao *m);                   /* pontos com os bônus */
int missao_bateria(const Missao *m);                 /* unidades, arredondadas para cima */

/* Canto do sargento em pixels do mapa, entre o passo anterior e o atual. */
Ponto missao_pixels(const Missao *m);

#endif
