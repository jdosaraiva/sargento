#include "desenho.h"
#include "camera.h"
#include "tela.h"

#include <stdio.h>

static int camera;                     /* topo da vista, em pixels do mapa */

/* Retângulo em pixels do mapa, recortado na área visível. */
static void ret(int x, int y, int l, int a, uint32_t cor)
{
    int x0 = x, y0 = y - camera, x1 = x0 + l, y1 = y0 + a;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > VISTA_PX) x1 = VISTA_PX;
    if (y1 > VISTA_PX) y1 = VISTA_PX;
    if (x1 > x0 && y1 > y0)
        tela_retangulo(VISTA_X + x0, VISTA_Y + y0, x1 - x0, y1 - y0, cor);
}

/* ---------- figuras ---------- */

#define FIGURA_L 11
typedef const char *const Figura[];

static Figura sargento = {             /* V = capacete */
    "...VVVV....",
    "..VVVVVV...",
    "...PPPK....",
    "MM.PPPP....",
    "MMUUUUUUU..",
    "MMFFFFF....",
    "MMUUUUU....",
    "MM.UUUU....",
    "...UU.UU...",
    "...KK.KK...",
    NULL
};
static Figura pessoa = {               /* acenando */
    "...HHHH....",
    "..HHPPH..P.",
    "...PKPK..P.",
    "...PPPP.R..",
    "..RRRRRRR..",
    ".R.RRRR....",
    ".P.RRRR....",
    "...CCCC....",
    "...C..C....",
    "...K..K....",
    NULL
};
static Figura caramelo = {
    "...........",
    ".OO.....O..",
    "OAAAA....O.",
    "AKAAA....A.",
    "KAAAA...AA.",
    ".AAAAAAAAA.",
    "..AAAAAAAA.",
    "..AAAAAAA..",
    "..A.A.A.A..",
    "..O.O.O.O..",
    NULL
};
static Figura bateria = {
    "...........",
    "....WWW....",
    "..KKKKKKK..",
    "..KGGWGGK..",
    "..KGWWGGK..",
    "..KGWWWGK..",
    "..KGGWWGK..",
    "..KGGWGGK..",
    "..KKKKKKK..",
    "...........",
    NULL
};

static Figura escorpiao = {            /* anda para a direita */
    ".EE........",
    "E..E.......",
    "E.......E.E",
    "EE..EEE..E.",
    ".EEEEEEEEE.",
    "..E.E.E.E..",
    NULL
};
static Figura morcego_cima = {
    "BB.......BB",
    "BBBB.B.BBBB",
    ".BBBBBBBBB.",
    "...BWBWB...",
    "....BBB....",
    NULL
};
static Figura morcego_baixo = {
    ".....B.....",
    "...BBBBB...",
    ".BBBWBWBBB.",
    "BBBBBBBBBBB",
    "BB..BBB..BB",
    NULL
};

static uint32_t tinta(char letra, uint32_t capacete)
{
    switch (letra) {
    case 'P': return COR_ROSTO;
    case 'U': return COR_UNIFORME;
    case 'F': return COR_FAIXA;
    case 'M': return COR_MOCHILA;
    case 'K': return COR_CONTORNO;
    case 'H': return COR_CABELO;
    case 'R': return COR_PESSOA;
    case 'C': return COR_CALCA;
    case 'A': return COR_CARAMELO;
    case 'O': return COR_CARAMELO_ESC;
    case 'G': return COR_BATERIA;
    case 'W': return COR_TEXTO;
    case 'E': return COR_ESCORPIAO;
    case 'B': return COR_MORCEGO;
    default:  return capacete;
    }
}

/* Pontos vizinhos iguais na linha viram um retângulo só. */
static void figura(Figura f, int x, int y, int ponto, int olha, uint32_t capacete,
                   void (*r)(int, int, int, int, uint32_t))
{
    for (int l = 0; f[l]; l++)
        for (int c = 0; c < FIGURA_L; ) {
            int n = 1;
            char k = f[l][c];
            while (c + n < FIGURA_L && f[l][c + n] == k) n++;
            if (k != '.')
                r(x + (olha > 0 ? c : FIGURA_L - c - n) * ponto, y + l * ponto, n * ponto, ponto, tinta(k, capacete));
            c += n;
        }
}

static void boneco(int x, int y, int ponto, int olha, int voando, uint32_t capacete, int tempo_ms,
                   void (*r)(int, int, int, int, uint32_t))
{
    figura(sargento, x, y, ponto, olha, capacete, r);
    if (voando)
        r(x + (olha > 0 ? 0 : FIGURA_L - 2) * ponto, y + 8 * ponto, 2 * ponto,
          (tempo_ms / 80 % 2 ? 3 : 2) * ponto, COR_CHAMA);
}

void desenho_sargento(int x, int y, int ponto, int olha, int voando, uint32_t capacete, int tempo_ms)
{
    boneco(x, y, ponto, olha, voando, capacete, tempo_ms, tela_retangulo);
}

/* Quem foi resgatado sobe pelo cabo do helicóptero até sair pelo topo da vista.
   `passos`: desde o resgate; 0 = ainda espera. */
static void figura_no_bloco(Figura f, Ponto b, int olha, int sobe);
static void vitima(Figura f, Ponto b, int passos)
{
    const int total = RESGATE_MS * PASSOS_S / 1000;
    if (passos >= total)
        return;
    int sobe = passos ? (b.y * BLOCO_PX - camera + 2 * BLOCO_PX) * passos / total : 0;
    if (passos)
        ret(b.x * BLOCO_PX + BLOCO_PX / 2 - 1, camera, 2, b.y * BLOCO_PX - sobe - camera + 4, COR_CABO);
    figura_no_bloco(f, b, 1, sobe);
}

static void figura_no_bloco(Figura f, Ponto b, int olha, int sobe)
{
    int y = b.y * BLOCO_PX + 2 - sobe;
    if (y + BLOCO_PX > camera && y < camera + VISTA_PX)
        figura(f, b.x * BLOCO_PX, y, 2, olha, 0, ret);
}

/* ---------- mapa ---------- */

static uint32_t cor_celula(Celula c)
{
    switch (c) {
    case CEL_TIJOLO:   return COR_TIJOLO;
    case CEL_CONCRETO: return COR_CONCRETO;
    default:           return COR_TERRA;
    }
}

static void detalhe(const Mapa *m, const int *jatada, int bx, int by)
{
    const int x = bx * BLOCO_PX, y = by * BLOCO_PX, b = BLOCO_PX;
    const int sorte = (bx * 7 + by * 13) % 5;          /* igual em todo quadro */

    switch (mapa_celula(m, bx, by)) {
    case CEL_TIJOLO:
        ret(x, y + 6, b, 1, COR_TIJOLO_JUNTA);
        ret(x, y + 14, b, 1, COR_TIJOLO_JUNTA);
        ret(x + 10, y, 1, 6, COR_TIJOLO_JUNTA);
        ret(x + 4, y + 7, 1, 7, COR_TIJOLO_JUNTA);
        ret(x + 15, y + 7, 1, 7, COR_TIJOLO_JUNTA);
        break;
    case CEL_CONCRETO:
        break;
    case CEL_BARREIRA: {                               /* afina conforme leva jato */
        int gasta = 14 * jatada[mapa_qual_barreira(m, bx, by)] / (JATO_BARREIRA_MS * PASSOS_S / 1000);
        int l = b - gasta;
        ret(x + gasta / 2, y, l, b, COR_ENTULHO);
        ret(x + gasta / 2 + 1, y + 3, l * 4 / 10, 7, COR_TERRA);
        ret(x + gasta / 2 + l / 2, y + 12, l * 4 / 10, 8, COR_TERRA);
        return;
    }
    case CEL_BARREIRA_ABERTA:                          /* restos nas beiradas */
        if (mapa_solido(m, bx, by - 1)) ret(x + 4, y, 14, 3, COR_ENTULHO);
        if (mapa_solido(m, bx, by + 1)) ret(x + 2, y + b - 3, 18, 3, COR_ENTULHO);
        return;
    case CEL_TERRA:
        if (sorte < 2) ret(x + 4 + sorte * 6, y + 8, 6, 3, COR_TERRA_CLARA);
        break;
    default:
        if (sorte == 0 && by % 3 == 0) ret(x + 8, y + 8, 5, 5, COR_AR_DETALHE);
        return;
    }
    /* Beirada clara do lado do vão: mostra onde ele para. */
    uint32_t luz = mapa_celula(m, bx, by) == CEL_CONCRETO ? COR_CONCRETO_LUZ : COR_TERRA_CLARA;
    if (!mapa_solido(m, bx, by - 1)) ret(x, y, b, 3, luz);
    if (!mapa_solido(m, bx - 1, by)) ret(x, y, 2, b, luz);
    if (!mapa_solido(m, bx + 1, by)) ret(x + b - 2, y, 2, b, luz);
}

static void desenhar_mapa(const Mapa *m, const int *jatada)
{
    tela_retangulo(VISTA_X, VISTA_Y, VISTA_PX, VISTA_PX, COR_AR);
    /* Só os blocos visíveis, mais um de folga para a rolagem. */
    for (int by = camera / BLOCO_PX; by <= camera / BLOCO_PX + VISTA_BLOCOS && by < m->altura; by++) {
        for (int bx = 0; bx < MAPA_L; ) {              /* vizinhos iguais: um retângulo só */
            Celula c = mapa_celula(m, bx, by);
            int n = 1;
            while (bx + n < MAPA_L && mapa_celula(m, bx + n, by) == c) n++;
            if (c >= CEL_TERRA && c != CEL_BARREIRA)
                ret(bx * BLOCO_PX, by * BLOCO_PX, n * BLOCO_PX, BLOCO_PX, cor_celula(c));
            bx += n;
        }
        for (int bx = 0; bx < MAPA_L; bx++)
            detalhe(m, jatada, bx, by);
    }
}

/* ---------- bichos, jato e cargas ---------- */

static int px(int partes)
{
    return (int)((long long)partes * BLOCO_PX / BLOCO_PARTES);
}

static void bicho(const Bicho *b, int resto)
{
    int sobe = 0, l = FIGURA_L * 2;
    if (b->espantado) {                                /* foge para cima, piscando */
        if (b->espantado > FUGA_MS * PASSOS_S / 1000 || b->espantado / 4 % 2)
            return;
        sobe = b->espantado * 2;
    }
    int x = px(b->antes_x + (b->x - b->antes_x) * resto / 1000) + (px(BICHO_L) - l) / 2;
    int y = px(b->y) - sobe;
    if (y > camera + VISTA_PX || y + BLOCO_PX < camera)
        return;
    if (b->tipo == ESCORPIAO)
        figura(escorpiao, x, y, 2, b->dir, 0, ret);
    else
        figura(b->passos / 8 % 2 ? morcego_cima : morcego_baixo, x, y, 2, 1, 0, ret);
}

static void jato(const Missao *m, Ponto p, int tempo_ms)
{
    const int l = px(m->jato), olha = m->sargento.olha, y = p.y + px(SARGENTO_A) / 2 - 3;
    const int x = olha > 0 ? p.x + px(SARGENTO_L) : p.x - l;
    if (l <= 0)
        return;
    ret(x, y, l, 6, COR_JATO);
    for (int i = tempo_ms / 12 % 12; i < l; i += 12)   /* os riscos correm para a ponta */
        ret(olha > 0 ? x + i : x + l - i - 5, y + 2, 5, 2, COR_JATO_LUZ);
    int ponta = olha > 0 ? x + l : x;                  /* respingos */
    int s = tempo_ms / 60 % 3 * 2;
    ret(ponta - 2 - olha * s, y - 3 - s, 3, 3, COR_JATO_LUZ);
    ret(ponta - 2 - olha * s, y + 6 + s, 3, 3, COR_JATO_LUZ);
}

static void cargas(const Missao *m)
{
    for (int i = 0; i < CARGAS; i++) {
        const Carga *c = &m->carga[i];
        if (!c->passos)
            continue;
        int x = c->bloco.x * BLOCO_PX, y = c->bloco.y * BLOCO_PX;
        int ritmo = c->passos > PASSOS_S ? 12 : 5;     /* pisca mais rápido no fim */
        ret(x + 5, y + 10, 12, 12, COR_CARGA);
        ret(x + 5, y + 14, 12, 3, COR_CONTORNO);
        ret(x + 9, y + 5, 4, 5, c->passos / ritmo % 2 ? COR_EXPLOSAO : COR_CONTORNO);
    }
}

static void explosao(const Missao *m)
{
    const int total = EXPLOSAO_MS * PASSOS_S / 1000;
    if (m->explosao_passos <= 0)
        return;
    int cx = m->explosao.x * BLOCO_PX + BLOCO_PX / 2, cy = m->explosao.y * BLOCO_PX + BLOCO_PX / 2;
    int raio = (CARGA_BLOCOS * BLOCO_PX + BLOCO_PX / 2) * (total - m->explosao_passos + 1) / total;
    ret(cx - raio, cy - raio * 6 / 10, raio * 2, raio * 12 / 10, COR_EXPLOSAO);
    ret(cx - raio * 6 / 10, cy - raio, raio * 12 / 10, raio * 2, COR_EXPLOSAO);
    ret(cx - raio / 2, cy - raio / 2, raio, raio, COR_TEXTO);
}

/* ---------- painel ---------- */

static void linha_painel(int y, const char *nome, int valor, uint32_t cor)
{
    char texto[16];
    snprintf(texto, sizeof texto, "%d", valor);
    tela_texto(PAINEL_X, y, TEXTO_ESCALA, COR_TEXTO_FRACO, nome);
    tela_texto(PAINEL_X + PAINEL_L - tela_largura_texto(TEXTO_ESCALA, texto), y, TEXTO_ESCALA, cor, texto);
}

static void painel(const Missao *m, const Painel *p, int sargento_y, int tempo_ms)
{
    char linha[32];
    const int x = PAINEL_X, unidades = missao_bateria(m), cheia = missao_dados(m->numero)->bateria;
    const int pouca = unidades <= BATERIA_AVISO, acesa = !pouca || tempo_ms / 250 % 2;

    snprintf(linha, sizeof linha, "Missão %d", m->numero);
    tela_texto(x, 22, TEXTO_ESCALA, COR_TEXTO, linha);
    if (p->jogador) {
        snprintf(linha, sizeof linha, "Jogador %d", p->jogador);
        tela_texto(x, 44, TEXTO_ESCALA, p->capacete, linha);
    } else
        tela_texto(x, 44, TEXTO_ESCALA, COR_TEXTO_FRACO, missao_dados(m->numero)->nome);

    linha_painel(74, "Bateria", unidades, pouca ? COR_BATERIA_BAIXA : COR_TEXTO);
    tela_retangulo(x, 96, PAINEL_L, 14, COR_CAIXA);
    int barra = (PAINEL_L - 4) * m->bateria / (cheia * PASSOS_S);     /* com extra, passa da cheia */
    if (barra > PAINEL_L - 4) barra = PAINEL_L - 4;
    if (acesa && barra > 0)
        tela_retangulo(x + 2, 98, barra, 10, pouca ? COR_BATERIA_BAIXA : COR_BATERIA);

    linha_painel(122, "Vidas", p->vidas, p->vidas == 1 ? COR_BATERIA_BAIXA : COR_TEXTO);
    linha_painel(144, "Cargas", m->cargas, COR_TEXTO);
    linha_painel(166, "Faltam", m->mapa.n_pessoas - m->n_salvas, COR_PESSOA);
    tela_texto(x, 188, TEXTO_ESCALA, m->caramelo ? COR_CARAMELO : COR_TEXTO_FRACO, m->caramelo ? "Caramelo ok" : "Caramelo -");
    tela_texto(x, 218, TEXTO_ESCALA, COR_TEXTO_FRACO, "Pontos");
    snprintf(linha, sizeof linha, "%d", p->pontos);
    tela_texto(x, 238, TEXTO_ESCALA, COR_DESTAQUE, linha);
    tela_texto(x, 266, TEXTO_ESCALA, COR_TEXTO_FRACO, "Recorde");
    snprintf(linha, sizeof linha, "%d", p->recorde);
    tela_texto(x, 286, TEXTO_ESCALA, COR_TEXTO, linha);

    /* Régua da altura: quem espera em rosa, o caramelo em laranja, o sargento piscando. */
    const int topo = 318, a = 138, total = m->mapa.altura * BLOCO_PX;
    tela_retangulo(x + 8, topo, 10, a, COR_CAIXA);
    tela_moldura(x + 6, topo - 2, 14, a + 4, 2, COR_BORDA);
    if (!m->caramelo)
        tela_retangulo(x + 4, topo + (a - 6) * m->mapa.caramelo.y / m->mapa.altura, 18, 6, COR_CARAMELO);
    for (int i = 0; i < m->mapa.n_pessoas; i++)
        if (!m->salva[i])
            tela_retangulo(x + 4, topo + (a - 6) * m->mapa.pessoa[i].y / m->mapa.altura, 18, 6, COR_PESSOA);
    tela_retangulo(x + 2, topo + (a - 6) * sargento_y / total, 22, 6, tempo_ms / 200 % 2 ? COR_TEXTO : p->capacete);
    tela_texto(x + 34, topo + a / 2 - 10, TEXTO_ESCALA, COR_TEXTO_FRACO, "Altura");
}

void desenho_jogo(const Missao *m, const Painel *painel_, int tempo_ms, const char *aviso)
{
    const Ponto p = missao_pixels(m);
    const int parado = m->causa || m->concluida;

    camera = camera_topo(p.y, m->mapa.altura);
    tela_limpar(COR_PAINEL);
    desenhar_mapa(&m->mapa, m->jatada);
    for (int i = 0; i < m->mapa.n_extras; i++)
        if (!m->pegou[i])
            figura_no_bloco(bateria, m->mapa.extra[i], 1, tempo_ms / 300 % 2);
    for (int i = 0; i < m->mapa.n_pessoas; i++)
        vitima(pessoa, m->mapa.pessoa[i], m->salva[i]);
    if (m->mapa.n_caramelos)
        vitima(caramelo, m->mapa.caramelo, m->caramelo);
    cargas(m);
    for (int i = 0; i < m->n_bichos; i++)
        bicho(&m->bicho[i], m->resto);
    if (m->jateando)
        jato(m, p, tempo_ms);
    /* A figura é mais larga que o corpo que bate nas paredes: fica centrada nele.
       Pisca ao perder a vida e enquanto está protegido. */
    if (!((m->causa || m->protecao) && tempo_ms / 90 % 2))
        boneco(p.x + (px(SARGENTO_L) - FIGURA_L * 2) / 2, p.y, 2, m->sargento.olha,
               m->sargento.propulsor && !parado, painel_->capacete, tempo_ms, ret);
    explosao(m);
    if (aviso) {
        int l = tela_largura_texto(TEXTO_ESCALA, aviso);
        tela_caixa(VISTA_X + VISTA_PX / 2, 60, l + 24, 34, COR_CAIXA, COR_BORDA);
        tela_texto(VISTA_X + (VISTA_PX - l) / 2, 50, TEXTO_ESCALA, COR_DESTAQUE, aviso);
    }
    painel(m, painel_, p.y, tempo_ms);
}
