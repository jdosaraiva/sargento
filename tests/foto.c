/* Fotografa o jogo sem o Wii: desenha com o código de verdade numa imagem PPM,
 * uma tela embaixo da outra, na saída padrão. Serve para conferir mapas e telas.
 *   gcc -I../source -I. foto.c piloto.c ../source/{telas,fluxo,partida,desenho,camera,mapa,mapas_dados,sargento,missao,fonte}.c
 *   ./a.out mapa 3     a missão 3 de cima a baixo
 *   ./a.out cenas      jato, carga, resgate e as telas */
#include "desenho.h"
#include "fonte.h"
#include "piloto.h"
#include "som.h"
#include "controle.h"
#include "telas.h"
#include "tela.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t foto[TELA_ALTURA][TELA_LARGURA][3];

void tela_retangulo(int x, int y, int l, int a, uint32_t cor)
{
    for (int j = y < 0 ? 0 : y; j < y + a && j < TELA_ALTURA; j++)
        for (int i = x < 0 ? 0 : x; i < x + l && i < TELA_LARGURA; i++)
            for (int k = 0; k < 3; k++) foto[j][i][k] = (uint8_t)(cor >> (16 - 8 * k));
}
void tela_limpar(uint32_t cor) { tela_retangulo(0, 0, TELA_LARGURA, TELA_ALTURA, cor); }
void tela_moldura(int x, int y, int l, int a, int e, uint32_t cor)
{
    tela_retangulo(x, y, l, e, cor); tela_retangulo(x, y + a - e, l, e, cor);
    tela_retangulo(x, y, e, a, cor); tela_retangulo(x + l - e, y, e, a, cor);
}
void tela_caixa(int cx, int cy, int l, int a, uint32_t fundo, uint32_t borda)
{
    tela_retangulo(cx - l / 2, cy - a / 2, l, a, fundo);
    tela_moldura(cx - l / 2, cy - a / 2, l, a, 2, borda);
}
int tela_largura_texto(int escala, const char *t)
{
    int n = 0;
    while (fonte_utf8(&t)) n++;
    return n * FONTE_CEL_L * escala;
}
void tela_texto(int x, int y, int e, uint32_t cor, const char *t)
{
    uint8_t cel[FONTE_CEL_A][FONTE_CEL_L];
    for (uint32_t c; (c = fonte_utf8(&t)) != 0; x += FONTE_CEL_L * e) {
        fonte_celula(fonte_indice(c), cel);
        for (int l = 0; l < FONTE_CEL_A; l++)
            for (int k = 0; k < FONTE_CEL_L; k++)
                if (cel[l][k]) tela_retangulo(x + k * e, y + l * e, e, e, cor);
    }
}

void tela_texto_centralizado(int y, int e, uint32_t cor, const char *t)
{
    tela_texto((TELA_LARGURA - tela_largura_texto(e, t)) / 2, y, e, cor, t);
}
unsigned controle_segura(int j) { (void)j; return 0; }
unsigned controle_apertou(int j) { (void)j; return 0; }
void som_tocar(Som s) { (void)s; }
void som_motor(EstadoMotor e) { (void)e; }

static void guardar(void) { fwrite(foto, 1, sizeof foto, stdout); }

static void fotografar(const Missao *m, const char *aviso)
{
    desenho_jogo(m, &(Painel){ .capacete = COR_JOGADOR_1, .vidas = 2, .pontos = m->pontos, .recorde = 12340 }, 1000, aviso);
    guardar();
}

static void mapa(int numero)
{
    static Missao m;
    if (missao_iniciar(&m, numero) != 0) exit(1);
    printf("P6\n%d %d\n255\n", TELA_LARGURA, TELA_ALTURA * 4);
    for (int i = 0; i < 4; i++) {
        sargento_iniciar(&m.sargento, i ? (Ponto){ 1, i * (m.mapa.altura - 1) / 3 - 3 * (i == 3) } : m.mapa.inicio);
        m.antes = m.sargento;
        fotografar(&m, NULL);
    }
}

static void cenas(void)
{
    static Missao m;
    static Telas t;
    printf("P6\n%d %d\n255\n", TELA_LARGURA, TELA_ALTURA * 8);
    missao_iniciar(&m, 3);                                   /* 1: jato no escorpião */
    sargento_iniciar(&m.sargento, (Ponto){ 5, 9 });
    for (int i = 0; i < 3; i++) missao_avancar(&m, CMD_JATO, 17);
    fotografar(&m, NULL);
    sargento_iniciar(&m.sargento, (Ponto){ 9, 25 });         /* 2: barreira pela metade */
    m.sargento.olha = -1;
    for (int i = 0; i < 160; i++) missao_avancar(&m, CMD_JATO, 17);
    m.sargento.propulsor = 1;
    fotografar(&m, NULL);
    missao_por_carga(&m);                                    /* 3: explosão */
    sargento_iniciar(&m.sargento, (Ponto){ 14, 25 });
    while (!m.explosao_passos) missao_avancar(&m, 0, 17);
    for (int i = 0; i < 9; i++) missao_avancar(&m, 0, 17);
    fotografar(&m, NULL);
    sargento_iniciar(&m.sargento, m.mapa.caramelo);          /* 4: o caramelo sobe pelo cabo */
    for (int i = 0; i < 25; i++) missao_avancar(&m, 0, 17);
    fotografar(&m, "Caramelo a salvo!");
    telas_iniciar(&t, 12340);
    t.jogadores = 2;
    telas_quadro(&t, BOTAO_2, 16); guardar();                /* 5: início */
    t.fluxo.partida.jogador[0].missao = m;
    t.fluxo.tela = T_FIM_MISSAO; telas_quadro(&t, 0, 16); guardar();
    t.fluxo.tela = T_GAME_OVER;  telas_quadro(&t, 0, 16); guardar();
    t.fluxo.partida.jogador[1].pontos = 4200;
    t.fluxo.tela = T_PLACAR;     telas_quadro(&t, 0, 16); guardar();
}

int main(int argc, char **argv)
{
    if (argc > 2 && strcmp(argv[1], "mapa") == 0) mapa(atoi(argv[2]));
    else cenas();
    return 0;
}
