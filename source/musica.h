/* Músicas do jogo: partituras, sequenciador (diz QUANDO tocar cada nota) e
 * instrumentos (gera o som de cada nota).
 * C puro, sem nada do Wii: compila e é testado no PC. */
#ifndef MUSICA_H
#define MUSICA_H

#include <stdint.h>

typedef enum {
    MUS_DIA,                   /* fases 1 a 7; repete */
    MUS_NOITE,                 /* fases 8 a 14; repete */
    MUS_TITULO,                /* repete */
    MUS_CONCLUIDA,             /* daqui para baixo, vinhetas: tocam uma vez */
    MUS_VIDA,
    MUS_VIRADA,
    MUS_GAME_OVER,
    MUS_ENCERRAMENTO,
    N_MUSICAS
} MusicaId;

typedef enum { INSTR_MELODIA, INSTR_CAVAQUINHO, INSTR_BAIXO, INSTR_PANDEIRO, N_INSTRUMENTOS } Instrumento;

/* Um som pronto para tocar: cada nota diferente (altura, duração e jeito de
   tocar) é gravada uma vez, na abertura do jogo. */
typedef struct {
    Instrumento instrumento;
    int noite;                 /* som mais tenso, da volta 2 */
    int nota;                  /* MIDI; no cavaquinho, o acorde; no pandeiro, a batida */
    int ms;
    int tremula;               /* nota longa da melodia */
} Timbre;

typedef struct {
    int timbre;                /* índice em musica_timbre */
    int atraso_ms;             /* a partir de agora */
    int volume;                /* 0 a 100 */
} EventoMusica;

typedef struct {
    MusicaId id;
    int      tocando;
    int      passo;            /* próximo passo da partitura (semicolcheias) */
    double   ms_ate_passo;     /* quanto falta para ele */
} Musica;

#define MUSICA_MAX_TIMBRES 200
#define MUSICA_MAX_EVENTOS   8 /* por passo, no máximo 5 */

/* Lê as partituras e monta a lista de timbres. Chamar antes de tudo.
   Retorna quantos são, ou -1 se alguma partitura está errada. */
int musica_preparar(void);

const Timbre *musica_timbre(int i);
int  musica_timbre_amostras(int i);              /* múltiplo de 16 */
void musica_timbre_gerar(int i, int16_t *saida); /* mono, 16 bits, SOM_TAXA */

int musica_passos(MusicaId id);
int musica_duracao_ms(MusicaId id);
int musica_repete(MusicaId id);

void musica_iniciar(Musica *m, MusicaId id);     /* do começo */
void musica_parar(Musica *m);

/* Avança `janela_ms` e devolve as notas que começam nessa janela, com o
   atraso de cada uma desde o início dela. Retorna quantas. Uma vinheta que
   acaba deixa de tocar. */
int musica_avancar(Musica *m, int janela_ms, EventoMusica *saida, int max);

#endif
