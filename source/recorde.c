#include "recorde.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define FORMATO "sargento-recorde 1 %d %08x\n"

static unsigned soma(int pontos)
{
    uint32_t h = 2166136261u;                    /* FNV-1a dos 4 bytes do valor */
    for (int i = 0; i < 4; i++) {
        h ^= (uint32_t)pontos >> (8 * i) & 0xFF;
        h *= 16777619u;
    }
    return (unsigned)h;
}

/* -1 = não abre ou não confere. */
static int ler(const char *arquivo)
{
    char tem[64], certo[64];
    int pontos;
    unsigned conferencia;
    FILE *f = fopen(arquivo, "rb");
    if (!f)
        return -1;
    size_t n = fread(tem, 1, sizeof tem - 1, f);
    fclose(f);
    tem[n] = '\0';
    if (sscanf(tem, "sargento-recorde 1 %9d %8x", &pontos, &conferencia) != 2 ||
        pontos < 0 || pontos > RECORDE_MAX || conferencia != soma(pontos))
        return -1;
    snprintf(certo, sizeof certo, FORMATO, pontos, soma(pontos));
    return strcmp(tem, certo) == 0 ? pontos : -1;
}

static int nome_novo(const char *arquivo, char *novo, size_t tamanho)
{
    int n = snprintf(novo, tamanho, "%s.novo", arquivo);
    return n > 0 && (size_t)n < tamanho;
}

int recorde_ler(const char *arquivo)
{
    char novo[128];
    int a = ler(arquivo), b = nome_novo(arquivo, novo, sizeof novo) ? ler(novo) : -1;
    int maior = a > b ? a : b;                   /* a troca pode ter parado no meio */
    return maior > 0 ? maior : 0;
}

int recorde_gravar(const char *arquivo, int pontos)
{
    char novo[128];
    if (pontos < 0 || pontos > RECORDE_MAX || !nome_novo(arquivo, novo, sizeof novo))
        return 0;
    FILE *f = fopen(novo, "wb");
    if (!f)
        return 0;
    int ok = fprintf(f, FORMATO, pontos, soma(pontos)) > 0;
    if (fclose(f) != 0)
        ok = 0;
    if (!ok || ler(novo) != pontos)
        return 0;
    remove(arquivo);                             /* no cartão, rename não substitui */
    return rename(novo, arquivo) == 0;
}
