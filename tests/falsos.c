#include "falsos.h"
#include "config.h"
#include "controle.h"
#include "fonte.h"
#include "som.h"
#include "tela.h"

#include <stdio.h>
#include <string.h>

int      falso_textos, falso_fora_da_margem, falso_fora_da_tela;
unsigned falso_segurados[4];
static char vistos[64][64];

void falso_limpar(void)
{
    falso_textos = falso_fora_da_margem = falso_fora_da_tela = 0;
}

int falso_viu(const char *texto)
{
    for (int i = 0; i < falso_textos && i < 64; i++)
        if (strcmp(vistos[i], texto) == 0)
            return 1;
    return 0;
}

void tela_limpar(uint32_t cor) { (void)cor; }

void tela_retangulo(int x, int y, int largura, int altura, uint32_t cor)
{
    (void)cor;
    if (x < 0 || y < 0 || largura <= 0 || altura <= 0 || x + largura > TELA_LARGURA || y + altura > TELA_ALTURA)
        falso_fora_da_tela++;
}

void tela_caixa(int cx, int cy, int largura, int altura, uint32_t fundo, uint32_t borda)
{
    (void)borda;
    tela_retangulo(cx - largura / 2, cy - altura / 2, largura, altura, fundo);
}

int tela_largura_texto(int escala, const char *texto)
{
    int n = 0;
    while (fonte_utf8(&texto)) n++;
    return n * FONTE_CEL_L * escala;
}

void tela_texto(int x, int y, int escala, uint32_t cor, const char *texto)
{
    (void)cor;
    if (falso_textos < 64)
        snprintf(vistos[falso_textos], sizeof vistos[0], "%s", texto);
    falso_textos++;
    if (x < MARGEM_PX || y < MARGEM_PX || x + tela_largura_texto(escala, texto) > TELA_LARGURA - MARGEM_PX ||
        y + FONTE_CEL_A * escala > TELA_ALTURA - MARGEM_PX)
        falso_fora_da_margem++;
}

void tela_texto_centralizado(int y, int escala, uint32_t cor, const char *texto)
{
    tela_texto((TELA_LARGURA - tela_largura_texto(escala, texto)) / 2, y, escala, cor, texto);
}

unsigned controle_segura(int jogador) { return falso_segurados[jogador]; }

void tela_moldura(int x, int y, int largura, int altura, int espessura, uint32_t cor)
{
    (void)espessura;
    tela_retangulo(x, y, largura, altura, cor);
}

unsigned controle_apertou(int jogador) { (void)jogador; return 0; }

void som_tocar(Som s) { (void)s; }
void som_motor(EstadoMotor e) { (void)e; }
