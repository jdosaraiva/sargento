#include "mapa.h"

#include <string.h>

int mapa_ler(Mapa *m, const char *const *linhas, int altura)
{
    memset(m, 0, sizeof *m);
    if (altura < 1 || altura > MAPA_A_MAX)
        return -1;
    m->altura = altura;
    for (int y = 0; y < altura; y++) {
        if (!linhas[y] || strlen(linhas[y]) != MAPA_L)
            return -1;
        for (int x = 0; x < MAPA_L; x++) {
            Celula c = CEL_AR;
            Ponto p = { x, y };
            switch (linhas[y][x]) {
            case '.': break;
            case '#': c = CEL_TERRA;    break;
            case 'T': c = CEL_TIJOLO;   break;
            case 'D': c = CEL_CONCRETO; break;
            case '=': c = CEL_BARREIRA; break;
            case 'S': m->inicio = p;   m->n_inicios++;   break;
            case 'C': m->caramelo = p; m->n_caramelos++; break;
            case 'P':
                if (m->n_pessoas == MAX_PESSOAS) return -1;
                m->pessoa[m->n_pessoas++] = p;
                break;
            case 'B':
                if (m->n_extras == MAX_EXTRAS) return -1;
                m->extra[m->n_extras++] = p;
                break;
            case 'E':
            case 'M':
                if (m->n_bichos == MAX_BICHOS) return -1;
                m->tipo_bicho[m->n_bichos] = linhas[y][x] == 'E' ? ESCORPIAO : MORCEGO;
                m->bicho[m->n_bichos++] = p;
                break;
            default:
                return -1;
            }
            m->celula[y][x] = (uint8_t)c;
        }
    }
    for (int x = 0; x < MAPA_L; x++)
        for (int y = 0; y < altura; y++) {
            if (m->celula[y][x] != CEL_BARREIRA) continue;
            if (y > 0 && m->celula[y - 1][x] == CEL_BARREIRA) {
                m->barreira[m->n_barreiras - 1].n++;
                continue;
            }
            if (m->n_barreiras == MAX_BARREIRAS) return -1;
            m->barreira[m->n_barreiras++] = (Barreira){ x, y, 1 };
        }
    return 0;
}

Celula mapa_celula(const Mapa *m, int x, int y)
{
    if (x < 0 || y < 0 || x >= MAPA_L || y >= m->altura)
        return CEL_TERRA;
    return (Celula)m->celula[y][x];
}

int mapa_solido(const Mapa *m, int x, int y)
{
    return mapa_celula(m, x, y) >= CEL_TERRA;
}

int mapa_qual_barreira(const Mapa *m, int x, int y)
{
    if (mapa_celula(m, x, y) == CEL_BARREIRA)
        for (int i = 0; i < m->n_barreiras; i++) {
            const Barreira *b = &m->barreira[i];
            if (b->x == x && y >= b->y && y < b->y + b->n)
                return i;
        }
    return -1;
}

void mapa_abrir_barreira(Mapa *m, int i)
{
    const Barreira *b = &m->barreira[i];
    for (int y = b->y; y < b->y + b->n; y++)
        m->celula[y][b->x] = CEL_BARREIRA_ABERTA;
}
