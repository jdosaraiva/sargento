#include "musica.h"
#include "config.h"

#include <math.h>
#include <string.h>

/* ---------- partituras ----------
 * Um compasso por linha: acorde, baixo e 8 semicolcheias da melodia, em que
 * "-" prolonga a nota e "." é pausa. As mesmas de referencia/tema_dia.py e
 * tema_noite.py, menos o compasso de final das amostras. */

typedef enum { DM, A7, D7, GM, E7, F_, C7, F7, BB, BO, N_ACORDES } Acorde;

typedef struct {
    Acorde      acorde;
    const char *baixo;
    const char *melodia;
} Compasso;

static const int acordes[N_ACORDES][3] = {
    [DM] = { 62, 65, 69 }, [A7] = { 61, 64, 67 }, [D7] = { 60, 66, 69 }, [GM] = { 62, 67, 70 },
    [E7] = { 62, 64, 68 }, [F_] = { 60, 65, 69 }, [C7] = { 60, 64, 70 }, [F7] = { 60, 63, 69 },
    [BB] = { 62, 65, 70 }, [BO] = { 62, 65, 68 },
};

static const Compasso parte_a[16] = {
    { DM, "D",  ". D5 F5 A5 G#5 A5 F5 D5" },    { A7, "C#", "C#5 - E5 G5 - Bb5 A5 G5" },
    { D7, "C",  "F#5 . A5 C6 B5 C6 A5 F#5" },   { GM, "Bb", "G5 - Bb5 D6 - Bb5 G5 -" },
    { GM, "G",  ". D6 C#6 D6 Bb5 G5 E5 G5" },   { DM, "A",  "F5 - A5 D6 - A5 F5 D5" },
    { E7, "G#", "E5 G#5 B5 D6 C6 B5 G#5 E5" },  { A7, "A",  "A5 - - C#5 E5 G5 F5 E5" },
    { DM, "D",  ". D5 F5 A5 G#5 A5 F5 D5" },    { A7, "C#", "C#5 - E5 G5 - Bb5 A5 G5" },
    { D7, "C",  "A5 C6 F#5 A5 D5 F#5 C5 D5" },  { GM, "Bb", "Bb4 D5 G5 Bb5 A5 G5 - -" },
    { GM, "G",  ". Bb5 A5 G5 E5 G5 Bb5 D6" },   { DM, "A",  "C#6 D6 A5 F5 - D5 F5 A5" },
    { A7, "A",  "G5 E5 C#5 E5 Bb5 A5 G5 E5" },  { DM, "D",  "D5 - A5 - D6 - . ." },
};

static const Compasso parte_b[16] = {
    { F_, "F",  "C6 - A5 C6 - A5 F5 A5" },      { D7, "F#", "F#5 A5 C6 D6 - C6 A5 F#5" },
    { GM, "G",  "G5 - Bb5 D6 - C6 Bb5 A5" },    { C7, "E",  "G5 E5 G5 Bb5 - G5 E5 C5" },
    { F_, "F",  "F5 A5 C6 F6 - E6 D6 C6" },     { D7, "F#", "D6 C6 A5 F#5 - A5 C6 A5" },
    { C7, "G",  "Bb5 G5 D5 G5 Bb5 A5 G5 E5" },  { F_, "F",  "F5 - - C5 F5 A5 C6 -" },
    { F7, "Eb", "Eb6 - C6 A5 - F5 A5 C6" },     { BB, "D",  "D6 - Bb5 F5 - Bb5 D6 F6" },
    { BO, "B",  "G#5 B5 D6 F6 E6 D6 B5 G#5" },  { F_, "C",  "A5 C6 F6 - C6 A5 F5 -" },
    { GM, "Bb", "G5 A5 Bb5 D6 C6 Bb5 A5 G5" },  { A7, "A",  "A5 C#6 E6 G6 - E6 C#6 A5" },
    { A7, "C#", "Bb5 A5 G5 E5 C#5 E5 G5 Bb5" }, { A7, "A",  "A5 - - . E5 F5 G5 G#5" },
};

static const Compasso intro[4] = {
    { DM, "D",  ". . . . . . . ." },            { DM, "D",  ". . . . . . . ." },
    { A7, "C#", ". . . . . . . ." },            { A7, "A",  "A4 Bb4 B4 C5 C#5 D5 Eb5 E5" },
};

/* No lugar do final das amostras: fica no lá com sétima, que pede a volta. */
static const Compasso volta[1] = { { A7, "A", "A5 - - . G5 F5 E5 C#5" } };

static const Compasso concluida[2] = {
    { C7, "C",  "G5 Bb5 C6 E6 - C6 D6 E6" },    { F_, "F",  "F6 - C6 - F6 - - ." },
};
static const Compasso vida[2] = {
    { A7, "A",  "A5 G#5 G5 F#5 F5 E5 Eb5 -" },  { DM, "D",  "D5 - - - A4 - - ." },
};
static const Compasso virada[4] = {
    { DM, "D",  "D5 - - - A5 - - -" },          { DM, "A",  "G#5 - A5 - F5 - D5 -" },
    { A7, "C#", "A4 Bb4 B4 C5 C#5 D5 Eb5 E5" }, { DM, "D",  "D5 - A5 - D6 - - ." },
};
static const Compasso game_over[3] = {
    { GM, "G",  "Bb5 - A5 - G5 - F5 -" },       { A7, "A",  "E5 - G5 - C#5 - - -" },
    { DM, "D",  "D5 - - - D5 - - ." },
};
static const Compasso encerramento[4] = {
    { F_, "F",  "C6 - A5 C6 - A5 F5 A5" },      { BB, "Bb", "D6 - Bb5 D6 F6 - D6 -" },
    { C7, "C",  "E6 D6 C6 Bb5 G5 Bb5 C6 E6" },  { F_, "F",  "F6 - C6 - F6 - - ." },
};

typedef struct {
    int bpm, noite, repete;
    struct { const Compasso *c; int n; } trecho[6];
} Partitura;

static const Partitura partituras[N_MUSICAS] = {
    [MUS_DIA]          = { 104, 0, 1, { { parte_a, 16 }, { parte_b, 16 }, { parte_a + 8, 7 }, { volta, 1 } } },
    [MUS_NOITE]        = { 124, 1, 1, { { intro, 4 }, { parte_a, 16 }, { parte_b + 8, 8 }, { parte_a + 8, 7 }, { volta, 1 } } },
    [MUS_TITULO]       = { 104, 0, 1, { { parte_a, 4 }, { parte_a + 12, 3 }, { volta, 1 } } },
    [MUS_CONCLUIDA]    = { 104, 0, 0, { { concluida, 2 } } },
    [MUS_VIDA]         = { 104, 0, 0, { { vida, 2 } } },
    [MUS_VIRADA]       = { 124, 1, 0, { { virada, 4 } } },
    [MUS_GAME_OVER]    = { 104, 1, 0, { { game_over, 3 } } },
    [MUS_ENCERRAMENTO] = { 104, 0, 0, { { encerramento, 4 } } },
};

/* ---------- da partitura para os passos ---------- */

#define PASSOS_COMPASSO 8
#define MAX_PASSOS     (44 * PASSOS_COMPASSO)
#define ATRASO_IMPAR_MS 12     /* o balanço do choro: os passos ímpares atrasam */

enum { BATIDA_CURTA, BATIDA_LONGA, BATIDA_GRAVE };

typedef struct {
    int16_t timbre;
    int16_t volume;
} Toque;

typedef struct {
    int n;
    Toque toque[5];
} Passo;

static Passo  passos[N_MUSICAS][MAX_PASSOS];
static int    n_passos[N_MUSICAS];
static Timbre timbres[MUSICA_MAX_TIMBRES];
static int    n_timbres;

static double ms_passo(MusicaId id)
{
    return 60000.0 / partituras[id].bpm / 4.0;
}

/* Lê "C#5" ou "Bb"; sem oitava, usa `oitava`. Avança o texto. -1 = erro. */
static int ler_nota(const char **s, int oitava)
{
    static const char letras[] = "C D EF G A B";
    const char *l = **s ? strchr(letras, **s) : NULL;
    if (!l || *l == ' ')
        return -1;
    int nota = (int)(l - letras);
    (*s)++;
    if (**s == '#')      { nota++; (*s)++; }
    else if (**s == 'b') { nota--; (*s)++; }
    if (**s >= '0' && **s <= '9')
        oitava = *(*s)++ - '0';
    return nota + 12 * (oitava + 1);
}

static int nota_baixo(const Compasso *c)
{
    const char *s = c->baixo;
    int nota = ler_nota(&s, 2);
    return nota >= 0 && nota < 41 ? nota + 12 : nota;
}

static int achar_timbre(Timbre t)
{
    for (int i = 0; i < n_timbres; i++) {
        const Timbre *o = &timbres[i];
        if (o->instrumento == t.instrumento && o->noite == t.noite && o->nota == t.nota &&
            o->ms == t.ms && o->tremula == t.tremula)
            return i;
    }
    if (n_timbres == MUSICA_MAX_TIMBRES)
        return -1;
    timbres[n_timbres] = t;
    return n_timbres++;
}

static int por(MusicaId id, int passo, Timbre t, int volume)
{
    Passo *p = &passos[id][passo];
    int i = achar_timbre(t);
    if (i < 0 || p->n == (int)(sizeof p->toque / sizeof p->toque[0]))
        return 0;
    p->toque[p->n].timbre = (int16_t)i;
    p->toque[p->n].volume = (int16_t)volume;
    p->n++;
    return 1;
}

static int por_melodia(MusicaId id, int base, const char *s, double ms, int noite)
{
    int nota[PASSOS_COMPASSO];                   /* 0 = pausa, -2 = prolonga */
    for (int i = 0; i < PASSOS_COMPASSO; i++) {
        while (*s == ' ') s++;
        if (*s == '-')      { nota[i] = -2; s++; }
        else if (*s == '.') { nota[i] = 0;  s++; }
        else if ((nota[i] = ler_nota(&s, 5)) < 0)
            return 0;
    }
    if (*s)
        return 0;
    for (int i = 0; i < PASSOS_COMPASSO; i++) {
        if (nota[i] <= 0)
            continue;
        int n = 1;
        while (i + n < PASSOS_COMPASSO && nota[i + n] == -2) n++;
        Timbre t = { INSTR_MELODIA, noite, nota[i], (int)(n * ms * 0.93), n > 1 };
        if (!por(id, base + i, t, i % 4 ? 87 : 100))
            return 0;
    }
    return 1;
}

/* Um compasso inteiro. `seguinte` = para onde o baixo caminha; NULL no fim
   de uma vinheta, que termina em dois acordes secos. */
static int por_compasso(MusicaId id, int base, int b, const Compasso *c, const Compasso *seguinte)
{
    const double ms = ms_passo(id);
    const int noite = partituras[id].noite;
    int grave = nota_baixo(c);

    if (grave < 0 || !por_melodia(id, base, c->melodia, ms, noite))
        return 0;

    /* Cavaquinho: o ritmo do choro alterna de um compasso para o outro. */
    static const unsigned char ritmo[2][PASSOS_COMPASSO] =
        { { 1, 0, 1, 1, 0, 0, 1, 0 }, { 0, 0, 1, 1, 0, 1, 0, 1 } };
    for (int i = 0; i < PASSOS_COMPASSO; i++) {
        if (!seguinte ? i % 4 != 0 : !noite && !ritmo[b % 2][i])
            continue;
        Timbre t = { INSTR_CAVAQUINHO, noite, (int)c->acorde, (int)(ms * 0.8), 0 };
        int volume = !noite ? 77 : i == 2 || i == 6 ? 100 : 54;
        if (!por(id, base + i, t, volume))
            return 0;
    }

    /* Baixo: de dia caminha; à noite insiste na mesma nota, em oitavas. */
    int nota[PASSOS_COMPASSO] = { 0 }, dura[PASSOS_COMPASSO] = { 0 };
    if (!seguinte) {
        nota[0] = grave; dura[0] = 3;
        nota[4] = grave; dura[4] = 4;
    } else {
        int prox = nota_baixo(seguinte), quinta = 0, perto = 99;
        if (prox < 0)
            return 0;
        for (int k = 0; k < 3; k++) {
            int z = acordes[c->acorde][k] - 12, d = z - (grave + 6);
            if (d < 0) d = -d;
            if (d < perto) { perto = d; quinta = z; }
        }
        int sobe = prox >= grave, chega = sobe ? prox - 1 : prox + 1;
        if (noite) {
            int seq[PASSOS_COMPASSO] = { grave, grave, grave + 12, grave, grave, quinta, grave + 12, chega };
            for (int i = 0; i < PASSOS_COMPASSO; i++) { nota[i] = seq[i]; dura[i] = 1; }
        } else {
            nota[0] = grave;                       dura[0] = 3;
            nota[3] = quinta;                      dura[3] = 1;
            nota[4] = quinta;                      dura[4] = 2;
            nota[6] = chega + (sobe ? -1 : 1);     dura[6] = 1;
            nota[7] = chega;                       dura[7] = 1;
        }
    }
    for (int i = 0; i < PASSOS_COMPASSO; i++) {
        Timbre t = { INSTR_BAIXO, 0, nota[i], (int)(dura[i] * ms * 0.9), 0 };
        if (dura[i] && !por(id, base + i, t, 100))
            return 0;
    }

    /* Pandeiro: platinelas em todo passo, abertas no 4 e no 8, e o couro no tempo. */
    for (int i = 0; i < (seguinte ? PASSOS_COMPASSO : 1); i++) {
        int aberta = i % 4 == 3;
        Timbre t = { INSTR_PANDEIRO, 0, aberta ? BATIDA_LONGA : BATIDA_CURTA, 50, 0 };
        Timbre g = { INSTR_PANDEIRO, 0, BATIDA_GRAVE, 140, 0 };
        if (!por(id, base + i, t, aberta ? 56 : 28))
            return 0;
        if (i % 4 == 0 && !por(id, base + i, g, noite ? 94 : i == 4 ? 100 : 50))
            return 0;
    }
    return 1;
}

int musica_preparar(void)
{
    n_timbres = 0;
    memset(passos, 0, sizeof passos);
    for (int id = 0; id < N_MUSICAS; id++) {
        const Compasso *c[MAX_PASSOS / PASSOS_COMPASSO];
        int n = 0;
        for (int t = 0; t < 6 && partituras[id].trecho[t].c; t++)
            for (int i = 0; i < partituras[id].trecho[t].n; i++) {
                if (n == MAX_PASSOS / PASSOS_COMPASSO)
                    return -1;
                c[n++] = &partituras[id].trecho[t].c[i];
            }
        for (int b = 0; b < n; b++) {
            const Compasso *seg = b + 1 < n ? c[b + 1] : partituras[id].repete ? c[0] : NULL;
            if (!por_compasso((MusicaId)id, b * PASSOS_COMPASSO, b, c[b], seg))
                return -1;
        }
        n_passos[id] = n * PASSOS_COMPASSO;
    }
    return n_timbres;
}

/* ---------- instrumentos ---------- */

const Timbre *musica_timbre(int i)
{
    return i >= 0 && i < n_timbres ? &timbres[i] : NULL;
}

int musica_timbre_amostras(int i)
{
    const Timbre *t = musica_timbre(i);
    return t ? (t->ms * (SOM_TAXA / 1000) + 15) / 16 * 16 : 0;
}

static double freq_midi(double nota)
{
    return 440.0 * pow(2.0, (nota - 69.0) / 12.0);
}

/* Onda de pulso sem a componente contínua. */
static double pulso(double fase, double largura)
{
    return (fase < largura ? 1.0 : -1.0) - (2.0 * largura - 1.0);
}

static double girar(double *fase, double passo)
{
    *fase += passo;
    if (*fase >= 1.0) *fase -= 1.0;
    return *fase;
}

void musica_timbre_gerar(int i, int16_t *saida)
{
    enum { FINAS = 4 };        /* contas por amostra: tira o chiado das notas agudas */
    const Timbre *t = musica_timbre(i);
    if (!t)
        return;
    const int total = musica_timbre_amostras(i), len = t->ms * (SOM_TAXA / 1000);
    const double dois_pi = 6.283185307179586, passo_s = 1.0 / SOM_TAXA;

    /* Envelope: ataque de 3 ms, queda até `resto` e soltura de 12 ms. */
    double queda = 0.12, resto = 0.55, ganho = 0;
    double f1 = 0, tres[3] = { 0, 0, 0 }, fase = 0, fase2 = 0;
    switch (t->instrumento) {
    case INSTR_MELODIA:
        if (t->noite) { queda = 0.10; resto = 0.50; }
        ganho = MUSICA_GANHO_MELODIA;
        f1 = freq_midi(t->nota);
        break;
    case INSTR_CAVAQUINHO:
        queda = t->noite ? 0.03 : 0.05;
        resto = t->noite ? 0.10 : 0.15;
        ganho = MUSICA_GANHO_CAVAQUINHO;
        for (int k = 0; k < 3; k++) tres[k] = freq_midi(acordes[t->nota][k]);
        break;
    case INSTR_BAIXO:
        queda = 0.30; resto = 0.70;
        ganho = MUSICA_GANHO_BAIXO;
        f1 = freq_midi(t->nota);
        break;
    default:
        ganho = MUSICA_GANHO_PANDEIRO;
        break;
    }

    uint32_t ruido = 0x2545F491u;
    double chiado = 0, cai = 1.0;
    const double fator = exp(-passo_s / (t->instrumento != INSTR_PANDEIRO ? queda :
                         t->nota == BATIDA_GRAVE ? 0.05 : t->nota == BATIDA_LONGA ? 0.03 : 0.012));

    memset(saida, 0, (size_t)total * sizeof *saida);
    for (int n = 0; n < len; n++, cai *= fator) {
        double seg = n * passo_s, v = 0;
        if (t->instrumento == INSTR_PANDEIRO) {
            if (t->nota == BATIDA_GRAVE)
                v = sin(dois_pi * (55 * seg + 3 * (1 - exp(-seg * 35))));
            else {
                if (n % 2 == 0) {
                    ruido ^= ruido << 13; ruido ^= ruido >> 17; ruido ^= ruido << 5;
                    chiado = (ruido & 0xFFFF) / 32768.0 - 1.0;
                }
                v = chiado;
            }
            v *= cai;
        } else {
            double f = f1;
            if (t->instrumento == INSTR_CAVAQUINHO)
                f = tres[(int)(seg * 50) % 3];     /* as 3 notas em rodízio rápido */
            if (t->tremula && seg > 0.12) {
                double entra = (seg - 0.12) * 8;
                f *= 1 + (t->noite ? 0.009 : 0.006) * sin(dois_pi * 6 * seg) * (entra < 1 ? entra : 1);
            }
            for (int k = 0; k < FINAS; k++) {
                double p = girar(&fase, f * passo_s / FINAS);
                if (t->instrumento == INSTR_BAIXO)
                    v += round((4 * fabs(p - 0.5) - 1) * 7.5) / 7.5;    /* triângulo em degraus */
                else if (t->instrumento == INSTR_CAVAQUINHO)
                    v += pulso(p, 0.5);
                else if (!t->noite)
                    v += pulso(p, 0.25);
                else                               /* fina, com outra uma oitava abaixo */
                    v += 0.8 * pulso(p, 0.125) +
                         0.45 * pulso(girar(&fase2, f * 0.5015 * passo_s / FINAS), 0.25);
            }
            v = v / FINAS * (resto + (1 - resto) * cai);
        }
        double falta = (len - 1 - n) * passo_s / 0.012;
        double env = seg < 0.003 ? seg / 0.003 : 1.0;
        saida[n] = (int16_t)(v * env * (falta < 1 ? falta : 1) * ganho);
    }
}

/* ---------- sequenciador ---------- */

int musica_passos(MusicaId id)     { return n_passos[id]; }
int musica_repete(MusicaId id)     { return partituras[id].repete; }
int musica_duracao_ms(MusicaId id) { return (int)(n_passos[id] * ms_passo(id) + 0.5); }

void musica_iniciar(Musica *m, MusicaId id)
{
    m->id = id;
    m->tocando = 1;
    m->passo = 0;
    m->ms_ate_passo = 0.0;
}

void musica_parar(Musica *m)
{
    m->tocando = 0;
}

int musica_avancar(Musica *m, int janela_ms, EventoMusica *saida, int max)
{
    int n = 0;
    if (!m->tocando || janela_ms <= 0)
        return 0;

    const double ms = ms_passo(m->id);
    double t = m->ms_ate_passo;
    while (t < janela_ms) {
        if (m->passo == n_passos[m->id]) {
            if (!partituras[m->id].repete) {
                m->tocando = 0;
                return n;
            }
            m->passo = 0;
        }
        const Passo *p = &passos[m->id][m->passo];
        for (int i = 0; i < p->n && n < max; i++, n++) {
            saida[n].timbre = p->toque[i].timbre;
            saida[n].volume = p->toque[i].volume;
            saida[n].atraso_ms = (int)t;
        }
        t += m->passo % 2 ? ms - ATRASO_IMPAR_MS : ms + ATRASO_IMPAR_MS;
        m->passo++;
    }
    m->ms_ate_passo = t - janela_ms;
    return n;
}
