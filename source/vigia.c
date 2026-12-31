#include "vigia.h"
#include "diario.h"

#include <grrlib.h>
#include <gccore.h>
#include <ogc/lwp.h>
#include <ogc/stm.h>
#include <wiiuse/wpad.h>
#include <stdio.h>
#include <unistd.h>

#define FILA_ARQUIVO "sd:/apps/sargento/fila.bin"
#define VOLTA_MS       100
#define PARADO_MS     4000          /* sem quadro novo por este tempo = travou */
#define DESLIGA_MS   15000          /* tempo para ver a TV antes de desligar */
#define BRANCO  0xEB80EB80u
#define VERDE   0x91369122u

static volatile unsigned passo, quadros, desligar, fim;
static lwp_t linha = LWP_THREAD_NULL;

static void botao_desligar(void)
{
    desligar = 1;
}

/* Quadrados direto na memória da TV, sem a GPU, que pode ser quem travou. */
static void quadrados(int n, int y, u32 cor)
{
    const int palavras = rmode->fbWidth / 2;
    for (int b = 0; b < 2; b++) {
        vu32 *tv = (vu32 *)xfb[b];
        if (!tv)
            continue;
        for (int i = 0; i < n; i++)
            for (int l = 0; l < 20; l++)
                for (int c = 0; c < 10; c++)
                    tv[(y + l) * palavras + 30 + i * 18 + c] = cor;
    }
}

/* A fila inteira do chip gráfico, lida direto da memória: mostra o último
   comando que ele recebeu e se algum foi apagado. */
static void salvar_fila(void)
{
    static u32 copia[2048];
    vu16 *cp = (vu16 *)0xCC000000;
    u32 inicio = cp[16] | (u32)cp[17] << 16, fim_fila = cp[18] | (u32)cp[19] << 16;
    u32 escrito = cp[26] | (u32)cp[27] << 16, lido = cp[28] | (u32)cp[29] << 16;
    diario("vigia: fila de %08X a %08X, lido %08X, escrito %08X",
           (unsigned)inicio, (unsigned)fim_fila, (unsigned)lido, (unsigned)escrito);
    FILE *f = fopen(FILA_ARQUIVO, "wb");
    if (!f)
        return;
    for (u32 a = inicio; a < fim_fila; a += sizeof copia) {
        vu32 *b = (vu32 *)(0xC0000000 | a);
        for (int k = 0; k < 2048; k++)
            copia[k] = b[k];
        fwrite(copia, 1, sizeof copia, f);
    }
    fclose(f);
    diario("vigia: fila gravada");
}

static void situacao(const char *titulo)
{
    u8 cheio, vazio, parada, ociosa, ponto;
    u32 tipo = 0;
    GX_GetGPStatus(&cheio, &vazio, &parada, &ociosa, &ponto);
    int wiimote = (int)WPAD_Probe(0, &tipo);
    diario("vigia: %s, quadro %u, passo %u", titulo, quadros, passo);
    diario("vigia: gpu cheio %d vazio %d parada %d ociosa %d ponto %d, wiimote %d, linha da tv %u",
           cheio, vazio, parada, ociosa, ponto, wiimote, (unsigned)VIDEO_GetCurrentLine());
}

static void *vigiar(void *nada)
{
    unsigned visto = 0, parado = 0;
    (void)nada;
    while (!fim) {
        usleep(VOLTA_MS * 1000);
        if (desligar) {
            diario("vigia: botao de desligar, quadro %u, passo %u", quadros, passo);
            STM_ShutdownToStandby();
        }
        parado = quadros == visto ? parado + VOLTA_MS : 0;
        visto = quadros;
        if (parado == PARADO_MS) {
            quadrados((int)passo, 60, BRANCO);      /* primeiro a TV: o cartão pode não responder */
            situacao("PAROU");
            salvar_fila();
            quadrados(1, 100, VERDE);               /* o diário foi gravado */
        }
        if (parado >= PARADO_MS + DESLIGA_MS)
            STM_ShutdownToStandby();
    }
    return NULL;
}

void vigia_iniciar(void)
{
    SYS_SetPowerCallback(botao_desligar);
    if (LWP_CreateThread(&linha, vigiar, NULL, NULL, 32 * 1024, 100) < 0)
        diario("vigia: nao iniciou");
    else
        diario("vigia: pronto");
}

void vigia_passo(Passo p)
{
    if (p == PASSO_QUADRO)
        quadros++;
    passo = p;
}

void vigia_desligar(void)
{
    if (linha == LWP_THREAD_NULL)
        return;
    fim = 1;
    LWP_JoinThread(linha, NULL);
    linha = LWP_THREAD_NULL;
}
