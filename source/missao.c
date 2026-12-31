#include "missao.h"
#include "mapas_dados.h"

#include <stdlib.h>
#include <string.h>

#define PASSOS(ms) ((ms) * PASSOS_S / 1000)

static const DadosMissao tabela[N_MISSOES] = TABELA_MISSOES;

const DadosMissao *missao_dados(int numero)
{
    return &tabela[numero - 1];
}

int missao_seguinte(int numero)
{
    for (int n = numero + 1; n <= N_MISSOES; n++)
        if (missao_texto(n))
            return n;
    return 0;
}

static int maior(int a, int b) { return a > b ? a : b; }

/* Distância em blocos, contando a diagonal como 1. */
static int distancia(Ponto a, Ponto b)
{
    return maior(abs(a.x - b.x), abs(a.y - b.y));
}

/* ---------- bichos ---------- */

/* O trecho é calculado no começo e não muda, mesmo que uma barreira abra. */
static void iniciar_bicho(Bicho *b, const Mapa *m, TipoBicho tipo, Ponto p)
{
    int e = p.x, d = p.x;
    const int limite = tipo == MORCEGO ? MORCEGO_BLOCOS : MAPA_L;
#define SERVE(x) (!mapa_solido(m, x, p.y) && (tipo == MORCEGO || mapa_solido(m, x, p.y + 1)))
    while (p.x - e < limite && SERVE(e - 1)) e--;
    while (d - p.x < limite && SERVE(d + 1)) d++;
#undef SERVE
    *b = (Bicho){ .tipo = tipo, .dir = 1, .min = e * BLOCO_PARTES, .max = (d + 1) * BLOCO_PARTES - BICHO_L };
    b->x = b->antes_x = p.x * BLOCO_PARTES + (BLOCO_PARTES - BICHO_L) / 2;
    b->y = tipo == MORCEGO ? p.y * BLOCO_PARTES + BLOCO_PARTES / 4 : (p.y + 1) * BLOCO_PARTES - BICHO_A;
}

static void andar_bicho(Bicho *b)
{
    b->antes_x = b->x;
    b->x += b->dir * (b->tipo == MORCEGO ? MORCEGO_VEL : ESCORPIAO_VEL);
    if (b->x <= b->min) { b->x = b->min; b->dir = 1; }
    if (b->x >= b->max) { b->x = b->max; b->dir = -1; }
    if (b->tipo == MORCEGO) {                        /* sobe e desce um quarto de bloco */
        const int meia = PASSOS_S / 2, passo = BLOCO_PARTES / 4 / meia;
        b->y += b->passos / meia % 2 ? -passo : passo;
        b->passos = (b->passos + 1) % (2 * meia);
    }
}

static int encosta(const Bicho *b, int x, int y, int l, int a)
{
    return !b->espantado && x < b->x + BICHO_L && x + l > b->x && y < b->y + BICHO_A && y + a > b->y;
}

/* ---------- começo e volta ---------- */

static void posicionar(Missao *m, Ponto p)
{
    sargento_iniciar(&m->sargento, p);
    m->antes = m->sargento;
    m->resto = 0;
    m->bateria = missao_dados(m->numero)->bateria * PASSOS_S;
    m->jateando = m->jato = 0;
}

int missao_iniciar(Missao *m, int numero)
{
    static Mapa mapa;
    const char *const *texto = missao_texto(numero);
    if (!texto || mapa_ler(&mapa, texto, missao_dados(numero)->altura) != 0) {
        memset(m, 0, sizeof *m);
        return -1;
    }
    missao_preparar(m, numero, &mapa);
    return 0;
}

void missao_preparar(Missao *m, int numero, const Mapa *mapa)
{
    memset(m, 0, sizeof *m);
    m->mapa = *mapa;
    m->numero = numero;
    m->cargas = CARGAS;
    m->volta = m->mapa.inicio;
    m->n_bichos = m->mapa.n_bichos;
    for (int i = 0; i < m->n_bichos; i++)
        iniciar_bicho(&m->bicho[i], &m->mapa, m->mapa.tipo_bicho[i], m->mapa.bicho[i]);
    posicionar(m, m->volta);
}

void missao_voltar(Missao *m)
{
    posicionar(m, m->volta);
    m->protecao = PASSOS(PROTECAO_MS);
    m->causa = CAUSA_NENHUMA;
    m->explosao_passos = 0;
    memset(m->carga, 0, sizeof m->carga);            /* a que estava armada se perde */
}

/* ---------- contas ---------- */

int missao_bateria(const Missao *m)
{
    return (m->bateria + PASSOS_S - 1) / PASSOS_S;
}

int missao_total(const Missao *m)
{
    return m->pontos + m->bonus_bateria + m->bonus_cargas;
}

static unsigned perder(Missao *m, Causa causa)
{
    if (m->causa)
        return 0;
    m->causa = causa;
    m->jateando = 0;
    return EV_PERDEU;
}

static unsigned gastar(Missao *m)
{
    int antes = missao_bateria(m);
    m->bateria -= m->sargento.propulsor ? GASTO_PROPULSOR : GASTO_NORMAL;
    if (m->bateria <= 0) {
        m->bateria = 0;
        return perder(m, CAUSA_BATERIA);
    }
    int agora = missao_bateria(m);
    return agora != antes && (agora == BATERIA_AVISO || agora <= BATERIA_FIM) ? EV_BATERIA_AVISO : 0;
}

/* ---------- jato e cargas ---------- */

static unsigned abrir(Missao *m, int i)
{
    mapa_abrir_barreira(&m->mapa, i);
    m->pontos += PONTOS_BARREIRA;
    return EV_BARREIRA;
}

/* Sai na altura do peito, para onde ele olha, e para na primeira parede. */
static unsigned jatear(Missao *m)
{
    const Sargento *s = &m->sargento;
    const int alcance = JATO_BLOCOS * BLOCO_PARTES, y = s->y + SARGENTO_A / 2, by = y / BLOCO_PARTES;
    const int bico = s->olha > 0 ? s->x + SARGENTO_L : s->x;
    int bx = (s->olha > 0 ? bico : bico - 1) / BLOCO_PARTES;
    unsigned ev = 0;

    while (!mapa_solido(&m->mapa, bx, by))
        bx += s->olha;
    int ate = s->olha > 0 ? bx * BLOCO_PARTES - bico : bico - (bx + 1) * BLOCO_PARTES;
    m->jateando = 1;
    m->jato = ate < alcance ? ate : alcance;

    int barreira = ate < alcance ? mapa_qual_barreira(&m->mapa, bx, by) : -1;
    if (barreira >= 0 && ++m->jatada[barreira] >= PASSOS(JATO_BARREIRA_MS))
        ev |= abrir(m, barreira);

    const int x = s->olha > 0 ? bico : bico - m->jato, grossura = BLOCO_PARTES / 2;
    for (int i = 0; i < m->n_bichos; i++)
        if (encosta(&m->bicho[i], x, y - grossura / 2, m->jato, grossura)) {
            m->bicho[i].espantado = 1;
            m->pontos += PONTOS_PERIGO;
            ev |= EV_ESPANTOU;
        }
    return ev;
}

RespostaCarga missao_por_carga(Missao *m)
{
    const Ponto p = sargento_bloco(&m->sargento);
    Carga *livre = NULL;
    if (m->causa || m->concluida || m->cargas == 0)
        return CARGA_ACABOU;
    if (!m->sargento.no_chao)
        return CARGA_NO_AR;
    for (int i = 0; i < m->mapa.n_pessoas; i++)
        if (!m->salva[i] && distancia(p, m->mapa.pessoa[i]) < CARGA_LONGE)
            return CARGA_VITIMA;
    if (!m->caramelo && distancia(p, m->mapa.caramelo) < CARGA_LONGE)
        return CARGA_VITIMA;
    for (int i = 0; i < CARGAS; i++) {
        if (m->carga[i].passos == 0)
            livre = &m->carga[i];
        else if (distancia(p, m->carga[i].bloco) == 0)
            return CARGA_REPETIDA;
    }
    if (!livre)
        return CARGA_REPETIDA;
    *livre = (Carga){ p, PASSOS(CARGA_MS) };
    m->cargas--;
    return CARGA_ARMADA;
}

static unsigned detonar(Missao *m, Ponto p)
{
    unsigned ev = EV_EXPLODIU;
    m->explosao = p;
    m->explosao_passos = PASSOS(EXPLOSAO_MS);
    for (int i = 0; i < m->mapa.n_barreiras; i++) {
        const Barreira *b = &m->mapa.barreira[i];
        for (int y = b->y; y < b->y + b->n; y++)
            if (distancia(p, (Ponto){ b->x, y }) <= CARGA_BLOCOS && mapa_celula(&m->mapa, b->x, y) == CEL_BARREIRA) {
                ev |= abrir(m, i);
                break;
            }
    }
    if (!m->protecao && distancia(p, sargento_bloco(&m->sargento)) <= CARGA_BLOCOS)
        ev |= perder(m, CAUSA_CARGA);
    return ev;
}

/* ---------- um passo ---------- */

static unsigned resgatar(Missao *m)
{
    unsigned ev = 0;
    if (!m->caramelo && sargento_toca(&m->sargento, m->mapa.caramelo)) {
        m->caramelo = 1;
        m->volta = m->mapa.caramelo;
        m->pontos += PONTOS_CARAMELO;
        ev |= EV_CARAMELO;
    }
    for (int i = 0; i < m->mapa.n_pessoas; i++)
        if (!m->salva[i] && sargento_toca(&m->sargento, m->mapa.pessoa[i])) {
            m->salva[i] = 1;
            m->n_salvas++;
            m->volta = m->mapa.pessoa[i];
            m->pontos += PONTOS_PESSOA;
            ev |= EV_PESSOA;
        }
    if ((ev & EV_PESSOA) && !missao_dados(m->numero)->enchente && m->n_salvas == m->mapa.n_pessoas) {
        m->concluida = 1;
        m->bonus_bateria = missao_bateria(m) * PONTOS_BATERIA;
        m->bonus_cargas = m->cargas * PONTOS_CARGA;
        m->jateando = 0;
        ev |= EV_CONCLUIDA;
    }
    return ev;
}

static unsigned passo(Missao *m, unsigned comandos)
{
    unsigned ev = 0;
    m->antes = m->sargento;
    sargento_passo(&m->sargento, &m->mapa, comandos);

    ev |= resgatar(m);                   /* vale mesmo no último instante */
    if (m->concluida)
        return ev;
    for (int i = 0; i < m->mapa.n_extras; i++)
        if (!m->pegou[i] && sargento_toca(&m->sargento, m->mapa.extra[i])) {
            m->pegou[i] = 1;
            m->bateria += BATERIA_EXTRA * PASSOS_S;
            ev |= EV_EXTRA;
        }

    for (int i = 0; i < m->n_bichos; i++)
        andar_bicho(&m->bicho[i]);
    m->jateando = m->jato = 0;
    if (comandos & CMD_JATO)             /* antes do choque: o bicho na frente do bico já foge */
        ev |= jatear(m);
    for (int i = 0; i < CARGAS; i++)
        if (m->carga[i].passos > 0 && --m->carga[i].passos == 0)
            ev |= detonar(m, m->carga[i].bloco);

    if (m->protecao > 0)
        m->protecao--;
    else
        for (int i = 0; i < m->n_bichos; i++)
            if (encosta(&m->bicho[i], m->sargento.x, m->sargento.y, SARGENTO_L, SARGENTO_A))
                ev |= perder(m, m->bicho[i].tipo == MORCEGO ? CAUSA_MORCEGO : CAUSA_ESCORPIAO);
    return m->causa ? ev : ev | gastar(m);
}

static void animar(Missao *m)
{
    if (m->caramelo) m->caramelo++;
    for (int i = 0; i < MAX_PESSOAS; i++)
        if (m->salva[i]) m->salva[i]++;
    for (int i = 0; i < m->n_bichos; i++)
        if (m->bicho[i].espantado) m->bicho[i].espantado++;
    if (m->explosao_passos > 0) m->explosao_passos--;
}

unsigned missao_avancar(Missao *m, unsigned comandos, int ms)
{
    unsigned ev = 0;
    m->resto += ms * PASSOS_S;
    while (m->resto >= 1000) {
        m->resto -= 1000;
        if (!m->causa && !m->concluida)
            ev |= passo(m, comandos);
        else {                                       /* tudo parado */
            m->antes = m->sargento;
            for (int i = 0; i < m->n_bichos; i++) m->bicho[i].antes_x = m->bicho[i].x;
        }
        animar(m);
    }
    return ev;
}

Ponto missao_pixels(const Missao *m)
{
    const Sargento *a = &m->antes, *b = &m->sargento;
    /* 1 pixel tem BLOCO_PARTES / BLOCO_PX partes. */
    int x = a->x + (b->x - a->x) * m->resto / 1000, y = a->y + (b->y - a->y) * m->resto / 1000;
    return (Ponto){ (int)((long long)x * BLOCO_PX / BLOCO_PARTES), (int)((long long)y * BLOCO_PX / BLOCO_PARTES) };
}
