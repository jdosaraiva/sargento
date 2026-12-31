/* Testes do S@rgento. Compilam com qualquer gcc comum:
 *   make -C tests
 * Não usam nada do Wii: falsos.c fica no lugar da TV, dos Wiimotes e do som. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "fonte.h"
#include "efeitos.h"
#include "musica.h"
#include "recorde.h"
#include "mistura.h"
#include "controle.h"
#include "telas.h"
#include "falsos.h"
#include "camera.h"
#include "mapas_dados.h"
#include "validador.h"
#include "piloto.h"

static int falhas, verificacoes;
static const char *teste_atual;

#define CONFERE(cond) do {                                                    \
        verificacoes++;                                                       \
        if (!(cond)) {                                                        \
            falhas++;                                                         \
            printf("  FALHOU [%s] %s:%d: %s\n", teste_atual, __FILE__, __LINE__, #cond); \
        }                                                                     \
    } while (0)

#define IGUAL(a, b) do {                                                      \
        long va_ = (long)(a), vb_ = (long)(b);                                \
        verificacoes++;                                                       \
        if (va_ != vb_) {                                                     \
            falhas++;                                                         \
            printf("  FALHOU [%s] %s:%d: %s == %s (%ld != %ld)\n",            \
                   teste_atual, __FILE__, __LINE__, #a, #b, va_, vb_);        \
        }                                                                     \
    } while (0)

static void teste_fonte(void)
{
    teste_atual = "fonte";
    /* Todo caractere dos textos do jogo tem glifo próprio (não vira '?'). */
    const char *t = "S@rgento Resgate no morro e na enchente Jogadores: < 4 > Recorde: 0 "
                    "2 começa HOME sai 1 volta Missão Bateria Voo Equilibrado Firme Solto Altura Pausa + continua sai para o título Túnel Prédio Acabou escorpião pegou cumprida quartel ficou trás 2º Só Cargas água ã é í ó ú â ê ô Á É Ç º + ! ";
    uint32_t c;
    int n = 0;
    while ((c = fonte_utf8(&t)) != 0) {
        CONFERE(fonte_indice(c) != fonte_indice('?'));
        n++;
    }
    CONFERE(n > 100);

    /* As larguras da tela de título cabem dentro da margem da TV. */
    CONFERE(8 * FONTE_CEL_L * TITULO_ESCALA <= TELA_LARGURA - 2 * MARGEM_PX);
    CONFERE(PAINEL_X + 20 + 9 * FONTE_CEL_L * TEXTO_ESCALA <= TELA_LARGURA - MARGEM_PX);
}

static void teste_efeitos(void)
{
    teste_atual = "efeitos sonoros";
    static int16_t buf[SOM_TAXA * 2];          /* 2 s: maior que qualquer efeito */

    for (int s = 0; s < N_SONS; s++) {
        int n = efeitos_amostras((Som)s);
        CONFERE(n > 0);
        IGUAL(n % 16, 0);                       /* múltiplo de 32 bytes */
        CONFERE(n <= (int)(sizeof buf / sizeof buf[0]));
        CONFERE(n < SOM_TAXA);                  /* nenhum efeito passa de 1 s */
        if (n <= 0 || n > (int)(sizeof buf / sizeof buf[0]))
            continue;

        efeitos_gerar((Som)s, buf);
        int pico = 0, nao_zero = 0;
        for (int i = 0; i < n; i++) {
            int a = buf[i] < 0 ? -buf[i] : buf[i];
            if (a > pico) pico = a;
            if (a) nao_zero++;
        }
        CONFERE(pico <= SOM_AMPLITUDE);         /* sem estourar */
        CONFERE(pico > SOM_AMPLITUDE / 4);      /* audível */
        CONFERE(nao_zero > n / 4);
        IGUAL(buf[0], 0);                       /* começa e termina em silêncio: sem estalo */
        if (s == SOM_MOTOR) CONFERE(abs(buf[n - 1]) < SOM_AMPLITUDE / 20);   /* emenda no começo */
        else IGUAL(buf[n - 1], 0);

        /* Mesmo efeito, mesmas amostras. */
        static int16_t outro[SOM_TAXA * 2];
        efeitos_gerar((Som)s, outro);
        CONFERE(memcmp(buf, outro, (size_t)n * sizeof buf[0]) == 0);
    }
    IGUAL(efeitos_amostras(N_SONS), 0);
}

/* Conta as notas e soma os instantes absolutos delas ao longo de `total_ms`,
   avançando em janelas de `janela_ms`. */
static int notas_em(MusicaId id, int total_ms, int janela_ms, double *soma_tempos)
{
    Musica m;
    static EventoMusica ev[4096];
    int n = 0, agora = 0;
    *soma_tempos = 0;
    musica_iniciar(&m, id);
    while (agora < total_ms) {
        int j = janela_ms < total_ms - agora ? janela_ms : total_ms - agora;
        int k = musica_avancar(&m, j, ev, 4096);
        for (int i = 0; i < k; i++) {
            CONFERE(ev[i].atraso_ms >= 0 && ev[i].atraso_ms < j);
            CONFERE(ev[i].volume > 0 && ev[i].volume <= 100);
            CONFERE(musica_timbre(ev[i].timbre) != NULL);
            *soma_tempos += agora + ev[i].atraso_ms;
        }
        n += k;
        agora += j;
    }
    return n;
}

static void teste_musica(void)
{
    teste_atual = "música";
    static EventoMusica ev[4096];
    Musica m;

    int n = musica_preparar();
    CONFERE(n > 0);                             /* todas as partituras se leem */
    IGUAL(musica_preparar(), n);                /* preparar de novo não muda nada */

    /* Compassos de 8 semicolcheias, no andamento da especificação. */
    IGUAL(musica_passos(MUS_DIA), 40 * 8);
    IGUAL(musica_passos(MUS_NOITE), 36 * 8);
    CONFERE(musica_duracao_ms(MUS_DIA) == 46154);          /* 104 bpm */
    CONFERE(musica_duracao_ms(MUS_NOITE) == 34839);        /* 124 bpm */

    for (int id = 0; id < N_MUSICAS; id++) {
        int dura = musica_duracao_ms((MusicaId)id);
        double s1, s2;
        if (musica_repete((MusicaId)id)) {
            /* Repete sem emenda: duas voltas têm o dobro de notas, e a
               segunda começa exatamente na hora em que a primeira acaba. */
            musica_iniciar(&m, (MusicaId)id);
            int uma = musica_avancar(&m, dura + 1, ev, 4096), na_volta = 0;
            for (int i = 0; i < uma; i++) na_volta += ev[i].atraso_ms >= dura - 1;
            CONFERE(na_volta >= 2 && na_volta <= 5);
            CONFERE(m.tocando);
        } else {
            CONFERE(dura >= 2000 && dura <= 5000);         /* vinhetas de 2 a 5 s */
            musica_iniciar(&m, (MusicaId)id);
            musica_avancar(&m, dura - 1, ev, 4096);
            CONFERE(m.tocando);
            musica_avancar(&m, 200, ev, 4096);
            CONFERE(!m.tocando);
            IGUAL(musica_avancar(&m, 1000, ev, 4096), 0);
        }
        /* Quadro a quadro dá as mesmas notas, nos mesmos instantes. */
        int a = notas_em((MusicaId)id, 20050, 20050, &s1);
        int b = notas_em((MusicaId)id, 20050, 17, &s2);
        IGUAL(a, b);
        CONFERE(s1 - s2 < a && s2 - s1 < a);               /* < 1 ms por nota */
    }

    /* A repetição termina no lá com sétima e volta ao ré menor. */
    musica_iniciar(&m, MUS_DIA);
    m.passo = musica_passos(MUS_DIA) - 1;
    int k = musica_avancar(&m, 1, ev, 16), baixo = 0;
    for (int i = 0; i < k; i++)
        if (musica_timbre(ev[i].timbre)->instrumento == INSTR_BAIXO) baixo = musica_timbre(ev[i].timbre)->nota;
    IGUAL(baixo, 49);                                      /* dó#, meio tom abaixo do ré */

    /* Pausa: sem avançar, continua do mesmo ponto. */
    musica_iniciar(&m, MUS_NOITE);
    musica_avancar(&m, 5000, ev, 4096);
    Musica antes = m;
    IGUAL(musica_avancar(&m, 0, ev, 4096), 0);
    CONFERE(m.passo == antes.passo && m.ms_ate_passo == antes.ms_ate_passo && m.tocando);

    /* Cada nota: alinhada, audível, sem estalo e sem estourar. */
    static int16_t buf[SOM_TAXA * 2];
    long total = 0;
    for (int i = 0; i < n; i++) {
        int q = musica_timbre_amostras(i), pico = 0;
        CONFERE(q > 0 && q % 16 == 0 && q <= SOM_TAXA * 2);
        if (q <= 0 || q > SOM_TAXA * 2) continue;
        musica_timbre_gerar(i, buf);
        for (int j = 0; j < q; j++) if (abs(buf[j]) > pico) pico = abs(buf[j]);
        CONFERE(pico > 1000 && pico < 9000);
        IGUAL(buf[0], 0); IGUAL(buf[q - 1], 0);
        total += q * 2L;
    }
    CONFERE(total < 4 * 1024 * 1024);
    printf("  música: %d notas gravadas, %ld KB\n", n, total / 1024);
}

/* ---------- telas ---------- */

static void quadro(Telas *t, unsigned apertou)
{
    falso_limpar();
    telas_quadro(t, apertou, 16);
    CONFERE(falso_textos > 0);
    IGUAL(falso_fora_da_margem, 0);             /* texto a 20 px ou mais da borda */
    IGUAL(falso_fora_da_tela, 0);
}

/* Deixa a cena de vida perdida ou de missão concluída terminar. */
static void cena(Telas *t)
{
    for (int i = 0; i < 200 && t->fluxo.tela == T_JOGO && (t->cena_ms > 0); i++) quadro(t, 0);
}

static Missao *da_vez(Telas *t) { return &t->fluxo.partida.jogador[t->fluxo.partida.vez].missao; }

static void perder_na_tela(Telas *t)
{
    da_vez(t)->bateria = 1;
    for (int i = 0; i < 3; i++) quadro(t, 0);
    CONFERE(falso_viu("Acabou a bateria!"));
    cena(t);
}

static void resgatar_na_tela(Telas *t)
{
    sargento_iniciar(&da_vez(t)->sargento, da_vez(t)->mapa.pessoa[0]);
    for (int i = 0; i < 3; i++) quadro(t, 0);
    CONFERE(falso_viu("Resgate completo!"));
    cena(t);
}

static void teste_telas(void)
{
    teste_atual = "telas";
    static Telas t;
    telas_iniciar(&t, 99999999);
    quadro(&t, 0);
    CONFERE(falso_viu("S@rgento")); CONFERE(falso_viu("Recorde: 99999999"));
    IGUAL(t.fluxo.tela, T_TITULO); IGUAL(t.jogadores, 1);
    quadro(&t, BOTAO_ESQUERDA); IGUAL(t.jogadores, 1);      /* de 1 a 4, sem dar a volta */
    for (int i = 2; i <= 6; i++) {
        quadro(&t, BOTAO_DIREITA);
        IGUAL(t.jogadores, i < MAX_JOGADORES ? i : MAX_JOGADORES);
    }
    for (int i = 0; i < 400; i++) quadro(&t, 0);            /* a animação inteira cabe na tela */
    quadro(&t, BOTAO_1);    IGUAL(t.fluxo.tela, T_TITULO);
    for (int i = 0; i < 3; i++) quadro(&t, BOTAO_ESQUERDA);
    IGUAL(t.jogadores, 1);

    /* Sozinho: missão 1, 3 e o encerramento. */
    quadro(&t, BOTAO_2);    IGUAL(t.fluxo.tela, T_INICIO); CONFERE(falso_viu("Escadaria"));
    falso_segurados[0] = BOTAO_2;                            /* o 2 que confirmou não vira jato */
    quadro(&t, BOTAO_2);    IGUAL(t.fluxo.tela, T_JOGO);
    for (int i = 0; i < 10; i++) quadro(&t, 0);
    IGUAL(da_vez(&t)->jateando, 0);
    falso_segurados[0] = 0;       quadro(&t, 0);
    falso_segurados[0] = BOTAO_2; quadro(&t, 0); quadro(&t, 0);
    IGUAL(da_vez(&t)->jateando, 1);
    int y = da_vez(&t)->sargento.y;
    falso_segurados[0] = BOTAO_CIMA;
    for (int i = 0; i < 40; i++) quadro(&t, 0);
    CONFERE(da_vez(&t)->sargento.y < y);
    quadro(&t, BOTAO_1);    CONFERE(falso_viu("Carga só no chão"));
    IGUAL(da_vez(&t)->cargas, CARGAS);
    falso_segurados[0] = 0;

    /* Pausa: nada anda. */
    quadro(&t, BOTAO_MAIS); IGUAL(t.fluxo.tela, T_PAUSA);
    static Missao parada;
    parada = *da_vez(&t);
    for (int i = 0; i < 60; i++) quadro(&t, 0);
    CONFERE(memcmp(&parada, da_vez(&t), sizeof parada) == 0);
    quadro(&t, BOTAO_MAIS); IGUAL(t.fluxo.tela, T_JOGO);

    /* Perde uma vida e segue; perde as outras e continua da mesma missão. */
    perder_na_tela(&t);
    IGUAL(t.fluxo.tela, T_JOGO); IGUAL(t.fluxo.partida.jogador[0].vidas, 2);
    resgatar_na_tela(&t);
    IGUAL(t.fluxo.tela, T_FIM_MISSAO); CONFERE(falso_viu("Missão cumprida!")); CONFERE(falso_viu("ficou para trás"));
    int pontos = t.fluxo.partida.jogador[0].pontos;
    CONFERE(pontos >= PONTOS_PESSOA + CARGAS * PONTOS_CARGA + 80 * PONTOS_BATERIA);
    quadro(&t, BOTAO_2);    IGUAL(t.fluxo.tela, T_INICIO); CONFERE(falso_viu("Beco"));
    quadro(&t, BOTAO_2);
    perder_na_tela(&t); perder_na_tela(&t);
    IGUAL(t.fluxo.tela, T_GAME_OVER);
    quadro(&t, BOTAO_2);    IGUAL(t.fluxo.tela, T_INICIO); CONFERE(falso_viu("Beco"));
    IGUAL(t.fluxo.partida.jogador[0].vidas, VIDAS_INICIAIS); IGUAL(t.fluxo.partida.jogador[0].pontos, 0);
    quadro(&t, BOTAO_2);
    da_vez(&t)->caramelo = 1;
    resgatar_na_tela(&t);
    IGUAL(t.fluxo.tela, T_FIM_MISSAO); CONFERE(falso_viu("a salvo"));
    quadro(&t, BOTAO_2);    IGUAL(t.fluxo.tela, T_ENCERRAMENTO); CONFERE(falso_viu("De volta ao quartel!"));
    IGUAL(partida_caramelos(&t.fluxo.partida.jogador[0]), 1);
    quadro(&t, BOTAO_2);    IGUAL(t.fluxo.tela, T_TITULO);
    quadro(&t, BOTAO_2); quadro(&t, BOTAO_2); quadro(&t, BOTAO_MAIS); quadro(&t, BOTAO_1);
    IGUAL(t.fluxo.tela, T_TITULO);
    for (int i = 0; i < VIDAS_INICIAIS; i++) { if (!i) { quadro(&t, BOTAO_2); quadro(&t, BOTAO_2); } perder_na_tela(&t); }
    IGUAL(t.fluxo.tela, T_GAME_OVER);
    quadro(&t, BOTAO_1);    IGUAL(t.fluxo.tela, T_TITULO);

    /* Recorde sobe junto com os pontos. */
    telas_iniciar(&t, 500);
    quadro(&t, BOTAO_2); quadro(&t, BOTAO_2);
    resgatar_na_tela(&t);
    IGUAL(t.recorde, t.fluxo.partida.jogador[0].pontos); CONFERE(t.recorde > 500);

    /* A quatro, até o placar. */
    telas_iniciar(&t, 0);
    for (int i = 0; i < 3; i++) quadro(&t, BOTAO_DIREITA);
    quadro(&t, BOTAO_2); quadro(&t, BOTAO_2);
    int trocas = 0;
    for (int i = 0; i < 100 && t.fluxo.tela != T_PLACAR; i++) {
        if (t.fluxo.tela == T_JOGO) perder_na_tela(&t);
        else { trocas += t.fluxo.tela == T_TROCA; quadro(&t, BOTAO_2); }
    }
    IGUAL(t.fluxo.tela, T_PLACAR); CONFERE(falso_viu("1º Jogador 4"));
    CONFERE(trocas >= 8);
    quadro(&t, BOTAO_2);    IGUAL(t.fluxo.tela, T_TITULO); IGUAL(t.jogadores, 4);
}

/* ---------- etapa 3: jato, cargas, bichos, resgates e vidas ---------- */

static void sala(Mapa *m, int altura);
static int sortear(int n);

/* Sala com o sargento em (5, 18), uma pessoa e um caramelo longe. */
static void sala_missao(Missao *m)
{
    static Mapa s;
    sala(&s, 40);
    s.inicio = (Ponto){ 5, 18 };
    s.pessoa[0] = (Ponto){ 2, 38 }; s.n_pessoas = 1;
    s.caramelo = (Ponto){ 17, 38 }; s.n_caramelos = 1;
    for (int x = 1; x < 19; x++) s.celula[19][x] = CEL_CONCRETO;
    s.barreira[0] = (Barreira){ 8, 16, 3 }; s.n_barreiras = 1;
    for (int y = 16; y < 19; y++) s.celula[y][8] = CEL_BARREIRA;
    missao_preparar(m, 1, &s);
}

static void teste_jato(void)
{
    teste_atual = "jato";
    static Missao m;
    sala_missao(&m);
    /* 4 s somados, com pausa no meio; os três blocos abrem juntos. */
    unsigned ev = 0;
    for (int i = 0; i < 120; i++) ev |= missao_avancar(&m, CMD_JATO, 50 / 3 + (i % 3 != 0));
    for (int i = 0; i < 60; i++) ev |= missao_avancar(&m, 0, 17);
    IGUAL(ev & EV_BARREIRA, 0);
    CONFERE(m.jatada[0] >= 118 && m.jatada[0] <= 121);
    int passos = 0;
    while (!(ev & EV_BARREIRA) && passos < 300) { ev |= missao_avancar(&m, CMD_JATO, 1000 / 60 + (passos % 3 != 0)); passos++; }
    CONFERE(passos >= 118 && passos <= 122);
    for (int y = 16; y < 19; y++) IGUAL(mapa_solido(&m.mapa, 8, y), 0);
    IGUAL(m.pontos, PONTOS_BARREIRA);
    missao_avancar(&m, CMD_JATO, 17); IGUAL(m.jato, JATO_BLOCOS * BLOCO_PARTES);

    /* Longe demais (mais de 4 blocos), de costas: nada. */
    sala_missao(&m);
    sargento_iniciar(&m.sargento, (Ponto){ 2, 18 });
    for (int i = 0; i < 300; i++) missao_avancar(&m, CMD_JATO, 17);
    IGUAL(m.jatada[0], 0);

    /* Espanta na hora, não atravessa parede, e o bicho espantado não machuca. */
    for (int parede = 0; parede < 2; parede++) {
        sala_missao(&m);
        Mapa mapa = m.mapa;
        mapa.barreira[0].x = 18;
        for (int y = 16; y < 19; y++) { mapa.celula[y][18] = CEL_BARREIRA; mapa.celula[y][8] = parede ? CEL_CONCRETO : CEL_AR; }
        mapa.bicho[0] = (Ponto){ 12, 18 }; mapa.tipo_bicho[0] = ESCORPIAO; mapa.n_bichos = 1;
        missao_preparar(&m, 1, &mapa);
        sargento_iniciar(&m.sargento, (Ponto){ parede ? 7 : 9, 18 });
        ev = 0;
        for (int i = 0; i < 100; i++) ev |= missao_avancar(&m, CMD_JATO, 17);
        IGUAL((ev & EV_ESPANTOU) != 0, !parede);
        IGUAL(m.pontos, parede ? 0 : PONTOS_PERIGO);
        IGUAL(ev & EV_PERDEU, 0);
        if (!parede) {
            sargento_iniciar(&m.sargento, (Ponto){ 12, 18 });
            for (int i = 0; i < 600; i++) ev |= missao_avancar(&m, 0, 17);
            IGUAL(ev & EV_PERDEU, 0);
        }
    }
}

static void teste_cargas(void)
{
    teste_atual = "cargas";
    static Missao m;
    for (int longe = 1; longe <= 4; longe++) {              /* abre até 2 blocos, com 2 s */
        sala_missao(&m);
        sargento_iniciar(&m.sargento, (Ponto){ 8 - longe, 18 });
        IGUAL(missao_por_carga(&m), CARGA_ARMADA); IGUAL(missao_por_carga(&m), CARGA_REPETIDA);
        IGUAL(m.cargas, CARGAS - 1);
        sargento_iniciar(&m.sargento, (Ponto){ 14, 18 });   /* do outro lado: longe */
        unsigned ev = 0;
        int passos = 0;
        while (!(ev & EV_EXPLODIU) && passos < 1000) { ev |= missao_avancar(&m, 0, 17); passos++; }
        CONFERE(passos >= 116 && passos <= 121);
        IGUAL((ev & EV_BARREIRA) != 0, longe <= CARGA_BLOCOS);
        IGUAL(ev & EV_PERDEU, 0);
    }
    for (int longe = 0; longe <= 4; longe++) {              /* machuca até 2 blocos, menos o protegido */
        for (int protegido = 0; protegido < 2; protegido++) {
            sala_missao(&m);
            missao_por_carga(&m);
            if (longe) sargento_iniciar(&m.sargento, (Ponto){ 5 - longe, 18 });
            unsigned ev = 0;
            for (int i = 0; i < 130; i++) { if (protegido) m.protecao = 10; ev |= missao_avancar(&m, 0, 17); }
            IGUAL((ev & EV_PERDEU) != 0, longe <= CARGA_BLOCOS && !protegido);
            if (ev & EV_PERDEU) IGUAL(m.causa, CAUSA_CARGA);
        }
    }
    /* Perto de vítima não arma e não gasta; depois do resgate, arma. */
    for (int longe = 1; longe <= 5; longe++) {
        sala_missao(&m);
        sargento_iniciar(&m.sargento, (Ponto){ 2 + longe, 38 });
        IGUAL(missao_por_carga(&m), longe < CARGA_LONGE ? CARGA_VITIMA : CARGA_ARMADA);
        sargento_iniciar(&m.sargento, (Ponto){ 17 - longe, 38 });
        m.cargas = 1;
        IGUAL(missao_por_carga(&m), longe < CARGA_LONGE ? CARGA_VITIMA : CARGA_ARMADA);
        m.caramelo = 1; m.cargas = 1; memset(m.carga, 0, sizeof m.carga);
        IGUAL(missao_por_carga(&m), CARGA_ARMADA);
        IGUAL(missao_por_carga(&m), CARGA_ACABOU);
    }
    sala_missao(&m);
    m.sargento.no_chao = 0; IGUAL(missao_por_carga(&m), CARGA_NO_AR);
}

static void teste_vidas_e_resgates(void)
{
    teste_atual = "vidas e resgates";
    static Missao m;
    for (int tipo = 0; tipo < 2; tipo++) {
        missao_iniciar(&m, 3);
        int i = 0;
        while (m.bicho[i].tipo != (tipo ? MORCEGO : ESCORPIAO)) i++;
        for (int k = 0; k < 2000; k++) {                    /* fica no trecho dele */
            missao_avancar(&m, 0, 17);
            m.bateria = 5000;
            CONFERE(m.bicho[i].x >= m.bicho[i].min && m.bicho[i].x <= m.bicho[i].max);
            CONFERE(abs(m.bicho[i].y / BLOCO_PARTES - m.mapa.bicho[i].y) == 0);
        }
        CONFERE(m.bicho[i].max > m.bicho[i].min);
        sargento_iniciar(&m.sargento, (Ponto){ (m.bicho[i].x + BICHO_L / 2) / BLOCO_PARTES, m.mapa.bicho[i].y });
        CONFERE(missao_avancar(&m, 0, 17) & EV_PERDEU);
        IGUAL(m.causa, tipo ? CAUSA_MORCEGO : CAUSA_ESCORPIAO);
        IGUAL(missao_avancar(&m, CMD_DIREITA, 500), 0);     /* parado até voltar */
        missao_voltar(&m);
        IGUAL(sargento_bloco(&m.sargento).x, m.mapa.inicio.x);
        IGUAL(missao_bateria(&m), 90);
        sargento_iniciar(&m.sargento, (Ponto){ (m.bicho[i].x + BICHO_L / 2) / BLOCO_PARTES, m.mapa.bicho[i].y });
        IGUAL(missao_avancar(&m, 0, 17) & EV_PERDEU, 0);    /* protegido por 2 s */
        IGUAL(m.protecao, PROTECAO_MS * PASSOS_S / 1000 - 1);
    }

    /* Volta ao caramelo; o que fez continua feito; a carga armada se perde. */
    sala_missao(&m);
    missao_por_carga(&m);
    m.pegou[0] = 1; mapa_abrir_barreira(&m.mapa, 0);
    sargento_iniciar(&m.sargento, m.mapa.caramelo);
    CONFERE(missao_avancar(&m, 0, 17) & EV_CARAMELO);
    IGUAL(m.pontos, PONTOS_CARAMELO);
    m.bateria = 1;
    CONFERE(missao_avancar(&m, 0, 34) & EV_PERDEU);
    missao_voltar(&m);
    IGUAL(sargento_bloco(&m.sargento).x, 17); IGUAL(sargento_bloco(&m.sargento).y, 38);
    IGUAL(m.cargas, CARGAS - 1); IGUAL(m.pegou[0], 1); IGUAL(mapa_solido(&m.mapa, 8, 17), 0);
    CONFERE(m.caramelo > 0);
    for (int i = 0; i < 200; i++) IGUAL(missao_avancar(&m, 0, 17) & (EV_EXPLODIU | EV_CARAMELO), 0);

    /* A última pessoa encerra, com os bônus certos. */
    int bat, cargas_ = m.cargas;
    sargento_iniciar(&m.sargento, m.mapa.pessoa[0]);
    unsigned ev = missao_avancar(&m, 0, 17);
    CONFERE((ev & EV_PESSOA) && (ev & EV_CONCLUIDA));
    bat = missao_bateria(&m);
    IGUAL(missao_total(&m), PONTOS_CARAMELO + PONTOS_PESSOA + bat * PONTOS_BATERIA + cargas_ * PONTOS_CARGA);
    IGUAL(missao_avancar(&m, CMD_CIMA, 5000), 0);
    IGUAL(missao_bateria(&m), bat);
}

static void teste_jogadores_separados(void)
{
    teste_atual = "jogadores separados";
    static Partida p;
    static Jogador antes[MAX_JOGADORES];
    partida_iniciar(&p, 4);
    for (int i = 0; i < 4000 && p.vez >= 0; i++) {
        int vez = p.vez;
        memcpy(antes, p.jogador, sizeof antes);
        if (sortear(60) == 0) missao_por_carga(&p.jogador[vez].missao);
        if (sortear(200) == 0) p.jogador[vez].missao.bateria = 1;
        unsigned ev = partida_avancar(&p, (unsigned)sortear(32), 50);
        if (ev & EV_PERDEU) partida_perder_vida(&p);
        for (int k = 0; k < 4; k++)
            if (k != vez) CONFERE(memcmp(&antes[k], &p.jogador[k], sizeof antes[k]) == 0);
    }
    CONFERE(p.vez < 0);

    /* Desempate: pontos, missão, pessoas; o empate total divide a posição. */
    Classificado c[MAX_JOGADORES];
    partida_iniciar(&p, 4);
    p.jogador[2].pontos = 10; p.jogador[1].pessoas = 1;
    IGUAL(partida_ranking(&p, c), 4);
    IGUAL(c[0].jogador, 2); IGUAL(c[1].jogador, 1); IGUAL(c[2].posicao, 3); IGUAL(c[3].posicao, 3);
    missao_iniciar(&p.jogador[3].missao, 3);
    partida_ranking(&p, c); IGUAL(c[1].jogador, 3);
}

/* ---------- etapa 2: mapa, voo, bateria e câmera ---------- */

static uint32_t sorteio = 2463534242u;
static int sortear(int n)
{
    sorteio ^= sorteio << 13; sorteio ^= sorteio >> 17; sorteio ^= sorteio << 5;
    return (int)(sorteio % (uint32_t)n);
}

static void teste_mapas(void)
{
    teste_atual = "mapas";
    static Mapa m;
    int prontas = 0;
    for (int n = 1; n <= N_MISSOES; n++) {
        const DadosMissao *d = missao_dados(n);
        if (!missao_texto(n)) continue;
        prontas++;
        IGUAL(mapa_ler(&m, missao_texto(n), d->altura), 0);
        const char *erro = validar_mapa(&m, d);
        if (erro) printf("  missão %d: %s\n", n, erro);
        CONFERE(erro == NULL);
    }
    CONFERE(prontas >= 1);
    CONFERE(missao_texto(0) == NULL && missao_texto(N_MISSOES + 1) == NULL);

    /* O validador acusa cada defeito, um de cada vez. */
    static char g[40][MAPA_L + 1];
    const char *l[40];
    const DadosMissao *d = missao_dados(1);
#define RECOMECA() for (int i = 0; i < 40; i++) { memcpy(g[i], missao_texto(1)[i], MAPA_L + 1); l[i] = g[i]; }
#define ACUSA() do { IGUAL(mapa_ler(&m, l, 40), 0); CONFERE(validar_mapa(&m, d) != NULL); } while (0)
    RECOMECA(); IGUAL(mapa_ler(&m, l, 40), 0); CONFERE(validar_mapa(&m, d) == NULL);
    RECOMECA(); g[5][0] = '.';   ACUSA();                    /* borda aberta */
    RECOMECA(); g[5][19] = '=';  ACUSA();
    RECOMECA(); g[37][3] = '.';  ACUSA();                    /* sem pessoa */
    RECOMECA(); g[24][16] = '.'; ACUSA();                    /* sem caramelo */
    RECOMECA(); g[15][2] = '.'; g[31][9] = '.'; ACUSA();     /* sem baterias */
    RECOMECA(); g[17][18] = '.'; ACUSA();                    /* buraco isolado */
    RECOMECA(); g[35][18] = '='; ACUSA();                    /* barreira no chão: o jato não alcança */
    RECOMECA(); g[38][3] = '.';  ACUSA();                    /* pessoa sem chão */
    RECOMECA(); g[1][1] = '?';   IGUAL(mapa_ler(&m, l, 40), -1);
    RECOMECA(); g[1][5] = 0;     IGUAL(mapa_ler(&m, l, 40), -1);
    CONFERE(mapa_solido(&m, -1, 5) && mapa_solido(&m, 5, 400));
}

/* Sala vazia de 20 x `altura`. */
static void sala(Mapa *m, int altura)
{
    memset(m, 0, sizeof *m);
    m->altura = altura;
    for (int y = 0; y < altura; y++)
        for (int x = 0; x < MAPA_L; x++)
            if (x == 0 || y == 0 || x == MAPA_L - 1 || y == altura - 1) m->celula[y][x] = CEL_TERRA;
}

static void teste_voo(void)
{
    teste_atual = "voo";
    static Mapa m;
    Sargento s;
    sala(&m, 60);
    {
        /* Anda a 5 blocos/s, e nunca mais que isso. */
        sargento_iniciar(&s, (Ponto){ 1, 58 });
        int maior = 0;
        for (int i = 0; i < 60; i++) { sargento_passo(&s, &m, CMD_DIREITA); if (s.vx > maior) maior = s.vx; }
        IGUAL(maior, 500); IGUAL(s.no_chao, 1); IGUAL(s.olha, 1);
        CONFERE(s.x > BLOCO_PARTES * 5);
        for (int i = 0; i < 60; i++) sargento_passo(&s, &m, 0);
        IGUAL(s.vx, 0);

        /* O propulsor leva 0,3 s para tirar do chão e chega a 4 blocos/s. */
        sargento_iniciar(&s, (Ponto){ 10, 58 });
        int y = s.y;
        for (int i = 0; i < 18; i++) { sargento_passo(&s, &m, CMD_CIMA); IGUAL(s.y, y); IGUAL(s.propulsor, 1); }
        sargento_passo(&s, &m, CMD_CIMA);
        CONFERE(s.y < y);
        for (int i = 0; i < 60; i++) sargento_passo(&s, &m, CMD_CIMA);
        IGUAL(s.vy, -400);
        int antes = s.y;
        for (int i = 0; i < 60; i++) sargento_passo(&s, &m, CMD_CIMA);
        IGUAL(antes - s.y, 4 * BLOCO_PARTES);          /* 4 blocos exatos em 1 s */

        /* Cair: até 8 blocos/s; "para baixo" chega lá antes. No ar, ligar não demora. */
        int tempo[2];
        for (int b = 0; b < 2; b++) {
            sargento_iniciar(&s, (Ponto){ 10, 3 });
            s.no_chao = 0;
            tempo[b] = 0;
            while (s.vy < 800 && tempo[b] < 200) { sargento_passo(&s, &m, b ? CMD_BAIXO : 0); tempo[b]++; }
            for (int i = 0; i < 20; i++) { sargento_passo(&s, &m, b ? CMD_BAIXO : 0); IGUAL(s.vy, 800); }
        }
        CONFERE(tempo[1] < tempo[0]);
        sargento_passo(&s, &m, CMD_CIMA);
        CONFERE(s.vy < 800);
    }

    /* Vão de 1 bloco no chão: com "para baixo", entra mesmo um pouco fora do lugar. */
    sala(&m, 20);
    for (int x = 1; x < 19; x++) if (x != 10) m.celula[10][x] = CEL_TIJOLO;
    for (int fora = -1500; fora <= 1500; fora += 100) {
        sargento_iniciar(&s, (Ponto){ 10, 9 });
        s.x += fora;
        for (int i = 0; i < 90; i++) sargento_passo(&s, &m, CMD_BAIXO);
        CONFERE(sargento_bloco(&s).y > 10);
        sargento_iniciar(&s, (Ponto){ 10, 18 });       /* e sobe por ele do mesmo jeito */
        s.x += fora;
        for (int i = 0; i < 240; i++) sargento_passo(&s, &m, CMD_CIMA);
        CONFERE(sargento_bloco(&s).y < 10);
    }
    /* Parado na beirada, não escorrega. */
    sargento_iniciar(&s, (Ponto){ 9, 9 });
    s.x += 2000;
    int x = s.x;
    for (int i = 0; i < 120; i++) sargento_passo(&s, &m, 0);
    IGUAL(s.x, x); IGUAL(s.no_chao, 1);

    /* Vão de 1 bloco na parede: entra voando, um pouco acima ou abaixo. */
    sala(&m, 20);
    for (int y = 1; y < 19; y++) if (y != 10) m.celula[y][10] = CEL_TIJOLO;
    for (int fora = -1200; fora <= 1200; fora += 100) {
        sargento_iniciar(&s, (Ponto){ 9, 10 });
        s.y += fora; s.no_chao = 0; s.vx = 300;
        for (int i = 0; i < 6; i++) sargento_passo(&s, &m, CMD_DIREITA);
        CONFERE(s.x + SARGENTO_L > 10 * BLOCO_PARTES);
    }
}

static int dentro_da_parede(const Mapa *m, const Sargento *s)
{
    for (int y = s->y / BLOCO_PARTES; y <= (s->y + SARGENTO_A - 1) / BLOCO_PARTES; y++)
        for (int x = s->x / BLOCO_PARTES; x <= (s->x + SARGENTO_L - 1) / BLOCO_PARTES; x++)
            if (mapa_solido(m, x, y)) return 1;
    return s->x < 0 || s->y < 0;
}

static void teste_nunca_atravessa(void)
{
    teste_atual = "nunca atravessa parede";
    static Missao m;
    int ruins = 0, saltos = 0;
    for (int k = 0; k < 2; k++)
        for (int rodada = 0; rodada < 40; rodada++) {
            missao_iniciar(&m, k ? 3 : 1);
            if (rodada % 2)                            /* começa em qualquer lugar livre */
                for (;;) {
                    Ponto b = { sortear(MAPA_L), sortear(m.mapa.altura) };
                    if (!mapa_solido(&m.mapa, b.x, b.y)) { sargento_iniciar(&m.sargento, b); break; }
                }
            unsigned c = 0;
            for (int i = 0; i < 6000; i++) {
                if (sortear(12) == 0) c = (unsigned)sortear(16);
                if (rodada >= 20 && sortear(20) == 0) {     /* velocidades absurdas */
                    m.sargento.vx = sortear(60001) - 30000;
                    m.sargento.vy = sortear(60001) - 30000;
                }
                int x = m.sargento.x, y = m.sargento.y;
                sargento_passo(&m.sargento, &m.mapa, c);
                ruins += dentro_da_parede(&m.mapa, &m.sargento);
                if (rodada < 20 && (abs(m.sargento.x - x) > 1300 || abs(m.sargento.y - y) > 1300)) saltos++;
            }
        }
    IGUAL(ruins, 0);
    IGUAL(saltos, 0);                                  /* o desvio das quinas não dá pulos */
}

static void teste_passo_fixo(void)
{
    teste_atual = "passo fixo";
    static Missao a, b;
    missao_iniciar(&a, 3); missao_iniciar(&b, 3);
    for (int i = 0; i < 300; i++) {                    /* o quadro dura quanto durar: dá no mesmo */
        unsigned c = (unsigned)sortear(32);
        int ms = 1 + sortear(PASSO_MAX_MS);
        missao_avancar(&a, c, ms);
        for (int k = 0; k < ms; k++) missao_avancar(&b, c, 1);
        CONFERE(memcmp(&a.sargento, &b.sargento, sizeof a.sargento) == 0);
        CONFERE(memcmp(&a, &b, sizeof a) == 0);
    }
    /* O desenho anda entre dois passos, sem voltar atrás. */
    missao_iniciar(&a, 1);
    int x = missao_pixels(&a).x, voltas = 0;
    for (int i = 0; i < 1500; i++) {
        missao_avancar(&a, CMD_DIREITA, 1);
        voltas += missao_pixels(&a).x < x;
        x = missao_pixels(&a).x;
    }
    IGUAL(voltas, 0);
}

static void teste_bateria(void)
{
    teste_atual = "bateria";
    static Missao m;
    IGUAL(missao_iniciar(&m, 1), 0); IGUAL(missao_iniciar(&m, 2), -1);
    missao_iniciar(&m, 1);
    IGUAL(missao_bateria(&m), 90);
    missao_avancar(&m, 0, 10000);
    IGUAL(m.bateria, 80 * PASSOS_S);                   /* 1 por segundo */
    missao_avancar(&m, CMD_CIMA, 10000);
    IGUAL(m.bateria, 60 * PASSOS_S);                   /* 2 com o propulsor */

    /* A extra soma 30, uma vez só, e pode passar da cheia. */
    missao_iniciar(&m, 1);
    for (int vez = 0; vez < 2; vez++) {
        sargento_iniciar(&m.sargento, m.mapa.extra[0]);
        unsigned ev = missao_avancar(&m, 0, 17);
        IGUAL((ev & EV_EXTRA) != 0, vez == 0);
    }
    IGUAL(m.bateria, 120 * PASSOS_S - 2);

    /* Avisa aos 15 e nos 5 últimos, depois acaba. */
    missao_iniciar(&m, 1);
    int avisos = 0, fins = 0;
    for (int i = 0; i < 100000; i += 10) {
        unsigned ev = missao_avancar(&m, 0, 10);
        avisos += (ev & EV_BATERIA_AVISO) != 0;
        fins += (ev & EV_PERDEU) != 0;
    }
    IGUAL(avisos, 6); IGUAL(fins, 1); IGUAL(m.bateria, 0); IGUAL(m.causa, CAUSA_BATERIA);
}

static void teste_camera(void)
{
    teste_atual = "câmera";
    for (int altura = 40; altura <= MAPA_A_MAX; altura += 20) {
        IGUAL(camera_topo(0, altura), 0);
        IGUAL(camera_topo((altura - 1) * BLOCO_PX, altura), altura * BLOCO_PX - VISTA_PX);
        int ruins = 0;
        for (int y = 0; y <= (altura - 1) * BLOCO_PX; y++) {
            int c = camera_topo(y, altura);
            ruins += c < 0 || c > altura * BLOCO_PX - VISTA_PX || y < c || y + BLOCO_PX > c + VISTA_PX;
        }
        IGUAL(ruins, 0);
    }
}

static void teste_piloto(void)
{
    teste_atual = "piloto";
    enum { VEZES = 20, TOQUE_PASSOS = 9 };             /* corrige o rumo a cada 150 ms, em média */
    static Missao m;
    for (int n = 1; n; n = missao_seguinte(n))
        for (int volta = 0; volta < 2; volta++) {      /* na segunda, passa antes no caramelo */
            int causas[5] = { 0 }, chegou = 0, perdidas = 0, de_primeira = 0, menos = 999, soma = 0;
            for (int vez = 0; vez < VEZES; vez++) {
                int vidas = VIDAS_INICIAIS, espera = 0;
                unsigned ev = 0, c = 0;
                missao_iniciar(&m, n);
                while (vidas && !(ev & EV_CONCLUIDA)) {
                    Ponto alvo = volta && !m.caramelo ? m.mapa.caramelo : m.mapa.pessoa[0];
                    if (espera-- <= 0) { c = piloto_comandos(&m, piloto_escala(&m, alvo)); espera = TOQUE_PASSOS / 2 + sortear(TOQUE_PASSOS); }
                    ev = missao_avancar(&m, c, 17);
                    if (ev & EV_PERDEU) { vidas--; perdidas++; causas[m.causa]++; missao_voltar(&m); }
                }
                if (!vidas) continue;
                chegou++;
                if (vidas < VIDAS_INICIAIS) continue;
                de_primeira++;
                soma += missao_bateria(&m);
                if (missao_bateria(&m) < menos) menos = missao_bateria(&m);
            }
            printf("  piloto, missão %d%s: %d de %d, %d sem perder vida; %d vidas perdidas (%d bateria, %d escorpião, %d morcego); sobram %d (mínimo %d)\n", n,
                   volta ? " com o caramelo" : "", chegou, VEZES, de_primeira, perdidas,
                   causas[CAUSA_BATERIA], causas[CAUSA_ESCORPIAO], causas[CAUSA_MORCEGO], de_primeira ? soma / de_primeira : 0, menos);
            IGUAL(chegou, VEZES);
            CONFERE(de_primeira >= VEZES * 3 / 4);
            CONFERE(menos >= 15);                      /* folga, sem usar cargas */
        }
}

/* ---------- recorde e mistura ---------- */

static void escrever(const char *arquivo, const char *texto)
{
    FILE *f = fopen(arquivo, "wb");
    CONFERE(f != NULL);
    if (f) { fputs(texto, f); fclose(f); }
}

static void teste_recorde(void)
{
    teste_atual = "recorde";
    static const char arq[] = "teste_recorde.txt", novo[] = "teste_recorde.txt.novo";
    remove(arq); remove(novo);

    IGUAL(recorde_ler(arq), 0);                             /* sem arquivo */
    IGUAL(recorde_gravar("pasta/que/nao/existe.txt", 10), 0);   /* sem cartão */
    IGUAL(recorde_ler("pasta/que/nao/existe.txt"), 0);

    IGUAL(recorde_gravar(arq, 61200), 1);
    IGUAL(recorde_ler(arq), 61200);
    IGUAL(recorde_gravar(arq, 135400), 1);                  /* por cima do antigo */
    IGUAL(recorde_ler(arq), 135400);
    CONFERE(fopen(novo, "rb") == NULL);                     /* não deixa sobra */
    IGUAL(recorde_gravar(arq, -1), 0);
    IGUAL(recorde_gravar(arq, RECORDE_MAX + 1), 0);
    IGUAL(recorde_ler(arq), 135400);

    /* Qualquer byte trocado ou arquivo cortado: conta como sem recorde. */
    char bom[64] = { 0 }, ruim[64];
    FILE *f = fopen(arq, "rb");
    size_t n = f ? fread(bom, 1, sizeof bom - 1, f) : 0;
    if (f) fclose(f);
    CONFERE(n > 20);
    for (size_t i = 0; i < n; i++) {
        memcpy(ruim, bom, sizeof ruim); ruim[i] ^= 1;
        escrever(arq, ruim); IGUAL(recorde_ler(arq), 0);
        memcpy(ruim, bom, sizeof ruim); ruim[i] = 0;
        escrever(arq, ruim); IGUAL(recorde_ler(arq), 0);
    }
    escrever(arq, "sargento-recorde 1 99999999999999999999 00000000\n"); IGUAL(recorde_ler(arq), 0);
    IGUAL(recorde_gravar(arq, 500), 1); IGUAL(recorde_ler(arq), 500);   /* e volta a gravar */

    /* Faltou luz no meio da troca. */
    escrever(novo, bom); IGUAL(recorde_ler(arq), 135400);   /* o novo já estava inteiro */
    remove(arq);         IGUAL(recorde_ler(arq), 135400);
    IGUAL(recorde_gravar(arq, 500), 1);
    escrever(novo, "sargento-rec"); IGUAL(recorde_ler(arq), 500);      /* o novo ficou pela metade */
    remove(arq); remove(novo);
}

static void teste_mistura(void)
{
    teste_atual = "mistura";
    int16_t a[4] = { 1000, 2000, 3000, 4000 }, alto[2] = { 30000, -30000 }, s[16], inteiro[1000], partes[1000];

    mistura_gerar(s, 16);
    for (int i = 0; i < 16; i++) IGUAL(s[i], 0);           /* nada tocando: silêncio */

    mistura_tocar(0, a, 4, 256, MISTURA_NORMAL, 0, 0);
    mistura_tocar(1, a, 4, 128, MISTURA_NORMAL, 2, 0);     /* metade do volume, 2 depois */
    mistura_gerar(s, 8);
    int16_t certo[8] = { 1000, 2000, 3500, 5000, 1500, 2000, 0, 0 };
    CONFERE(memcmp(s, certo, sizeof certo) == 0);

    mistura_tocar(0, a, 4, 256, MISTURA_NORMAL * 2, 0, 1); /* uma oitava acima, repetindo */
    mistura_gerar(s, 4);
    IGUAL(s[0], 1000); IGUAL(s[1], 3000); IGUAL(s[2], 1000); IGUAL(s[3], 3000);
    mistura_passo(0, MISTURA_NORMAL / 2);
    mistura_gerar(s, 4);
    IGUAL(s[0], 1000); IGUAL(s[1], 1000); IGUAL(s[2], 2000);
    mistura_parar(0);

    for (int k = 0; k < 3; k++) mistura_tocar(k, alto, 2, 256, MISTURA_NORMAL, 0, 0);
    mistura_gerar(s, 2);
    IGUAL(s[0], 32767); IGUAL(s[1], -32768);               /* satura, não dá a volta */

    /* Em partes ou de uma vez, o mesmo som. */
    for (int v = 0; v < 2; v++) {
        for (int k = 0; k < MISTURA_VOZES; k++)
            mistura_tocar(k, a, 4, 20, (uint32_t)(MISTURA_NORMAL / 7 * (k + 1)), k * 13, k % 2);
        if (v == 0) mistura_gerar(inteiro, 1000);
        else for (int i = 0; i < 1000; i += 50) mistura_gerar(partes + i, 50);
    }
    CONFERE(memcmp(inteiro, partes, sizeof partes) == 0);
    for (int k = -1; k <= MISTURA_VOZES; k++) mistura_parar(k);
    mistura_tocar(MISTURA_VOZES, a, 4, 256, MISTURA_NORMAL, 0, 0);   /* voz que não existe */
    mistura_gerar(s, 4);
    IGUAL(s[0], 0);
}

int main(void)
{
    teste_mapas();
    teste_voo();
    teste_nunca_atravessa();
    teste_passo_fixo();
    teste_bateria();
    teste_camera();
    teste_piloto();
    teste_jato();
    teste_cargas();
    teste_vidas_e_resgates();
    teste_jogadores_separados();
    teste_telas();
    teste_mistura();
    teste_recorde();
    teste_fonte();
    teste_efeitos();
    teste_musica();

    printf("%d verificações, %d falhas\n", verificacoes, falhas);
    return falhas ? 1 : 0;
}
