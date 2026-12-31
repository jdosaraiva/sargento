#include "telas.h"
#include "config.h"
#include "controle.h"
#include "desenho.h"
#include "som.h"
#include "tela.h"

#include <stdio.h>

static const uint32_t cor_jogador[MAX_JOGADORES] = {
    COR_JOGADOR_1, COR_JOGADOR_2, COR_JOGADOR_3, COR_JOGADOR_4
};

void telas_iniciar(Telas *t, int recorde)
{
    *t = (Telas){ .fluxo.tela = T_TITULO, .jogadores = 1, .recorde = recorde };
}

const char *telas_nome(TelaId tela)
{
    static const char *const nomes[N_TELAS] = {
        "titulo", "inicio", "jogo", "pausa", "troca", "fim da missao", "game over", "encerramento", "placar"
    };
    return (int)tela >= 0 && tela < N_TELAS ? nomes[tela] : "?";
}

/* ---------- título ---------- */

/* Casinhas empilhadas dos dois lados, com janelas acesas. */
static void morro(void)
{
    static const uint32_t cores[3] = { COR_CASA_1, COR_CASA_2, COR_CASA_3 };
    tela_limpar(COR_CEU);
    tela_retangulo(540, 40, 36, 36, COR_LUA);
    for (int i = 0; i < 16; i++) {
        int beira = i < 8 ? i : 15 - i;            /* mais alto nas beiras */
        int altura = 230 - beira * 22;
        tela_retangulo(i * 40, TELA_ALTURA - altura, 40, altura, COR_MORRO);
        for (int k = 0; k * 34 + 30 < altura; k++) {
            int y = TELA_ALTURA - altura + k * 34;
            tela_retangulo(i * 40 + 3, y + 4, 34, 26, cores[(i * 5 + k * 7) % 3]);
            if ((i * 3 + k * 5) % 4 == 0)
                tela_retangulo(i * 40 + 15, y + 12, 10, 10, COR_JANELA);
        }
    }
}

static void titulo(Telas *t, unsigned b)
{
    char linha[32];
    if (b & BOTAO_2) {
        som_tocar(SOM_CONFIRMAR);
        fluxo_comecar(&t->fluxo, t->jogadores);
        return;
    }
    if (b & BOTAO_ESQUERDA && t->jogadores > 1)             { t->jogadores--; som_tocar(SOM_MENU); }
    if (b & BOTAO_DIREITA  && t->jogadores < MAX_JOGADORES) { t->jogadores++; som_tocar(SOM_MENU); }

    morro();
    int balanco = t->tempo_ms / 50 % 32;           /* sobe e desce 16 px, um por vez */
    if (balanco > 16) balanco = 32 - balanco;
    desenho_sargento(TELA_LARGURA / 2 - 33, 184 + balanco, 6, 1, 1, cor_jogador[0], t->tempo_ms);

    tela_texto_centralizado(56, TITULO_ESCALA, COR_DESTAQUE, "S@rgento");
    tela_texto_centralizado(144, TEXTO_ESCALA, COR_TEXTO, "Resgate no morro e na enchente");

    tela_caixa(TELA_LARGURA / 2, 372, 330, 156, COR_CAIXA, COR_BORDA);
    snprintf(linha, sizeof linha, "Recorde: %d", t->recorde);
    tela_texto_centralizado(306, TEXTO_ESCALA, COR_TEXTO, linha);
    snprintf(linha, sizeof linha, "Jogadores:  < %d >", t->jogadores);
    tela_texto_centralizado(340, TEXTO_ESCALA, COR_TEXTO, linha);
    int largura = t->jogadores * 32 - 12;
    for (int i = 0; i < t->jogadores; i++)
        tela_retangulo((TELA_LARGURA - largura) / 2 + i * 32, 370, 20, 20, cor_jogador[i]);
    tela_texto_centralizado(412, TEXTO_ESCALA, COR_TEXTO_FRACO, "2 começa   HOME sai");
}

/* ---------- jogo ---------- */

static const Jogador *quem(const Telas *t)
{
    return &t->fluxo.partida.jogador[t->fluxo.quem];
}

static void recado(Telas *t, const char *texto)
{
    t->recado = texto;
    t->recado_ms = RECADO_MS;
}

static unsigned comandos(Telas *t, unsigned botoes)
{
    if (!(botoes & BOTAO_2))
        t->jato_solto = 1;
    return (botoes & BOTAO_ESQUERDA ? CMD_ESQUERDA : 0) | (botoes & BOTAO_DIREITA ? CMD_DIREITA : 0) |
           (botoes & BOTAO_CIMA ? CMD_CIMA : 0) | (botoes & BOTAO_BAIXO ? CMD_BAIXO : 0) |
           (botoes & BOTAO_2 && t->jato_solto ? CMD_JATO : 0);
}

static void por_carga(Telas *t, Missao *m)
{
    switch (missao_por_carga(m)) {
    case CARGA_ARMADA:   som_tocar(SOM_JOGOU_PETISCO); return;
    case CARGA_ACABOU:   recado(t, "Sem cargas: use o jato"); break;
    case CARGA_NO_AR:    recado(t, "Carga só no chão"); break;
    case CARGA_VITIMA:   recado(t, "Perto demais da vítima!"); break;
    case CARGA_REPETIDA: return;
    }
    som_tocar(SOM_GASOLINA);
}

static void avancar_jogo(Telas *t, unsigned b, int dt)
{
    static const char *const causas[] = {
        [CAUSA_NENHUMA] = "", [CAUSA_BATERIA] = "Acabou a bateria!", [CAUSA_ESCORPIAO] = "O escorpião pegou!",
        [CAUSA_MORCEGO] = "O morcego pegou!", [CAUSA_CARGA] = "Perto demais da carga!"
    };
    Partida *p = &t->fluxo.partida;
    Missao *m = &p->jogador[p->vez].missao;

    if ((t->recado_ms -= dt) <= 0)
        t->recado = NULL;
    if (m->causa || m->concluida) {
        som_motor(MOTOR_DESLIGADO);
        partida_avancar(p, 0, dt);                   /* só as animações */
        if ((t->cena_ms -= dt) > 0)
            return;
        if (m->concluida) fluxo_concluiu(&t->fluxo);
        else              fluxo_perdeu(&t->fluxo);
        t->recado = NULL;
        return;
    }
    if (b & BOTAO_1)
        por_carga(t, m);

    unsigned ev = partida_avancar(p, comandos(t, controle_segura(p->vez)), dt);
    if (ev & EV_EXTRA)         som_tocar(SOM_GORJETA);
    if (ev & EV_BATERIA_AVISO) som_tocar(SOM_GASOLINA);
    if (ev & EV_BARREIRA)      som_tocar(SOM_COMEU);
    if (ev & EV_ESPANTOU)      som_tocar(SOM_PEGOU_PETISCO);
    if (ev & EV_EXPLODIU)      som_tocar(SOM_BATIDA);
    if (ev & EV_PESSOA)        som_tocar(SOM_ENTREGA);
    if (ev & EV_CARAMELO)    { som_tocar(SOM_LATIDO); recado(t, "Caramelo a salvo!"); }
    if (ev & EV_PERDEU)      { som_tocar(SOM_SEM_GASOLINA); recado(t, causas[m->causa]); t->cena_ms = PERDEU_MS; }
    if (ev & EV_CONCLUIDA)   { recado(t, "Resgate completo!"); t->cena_ms = t->recado_ms = VENCEU_MS; }
    if (ev & EV_PERDEU)        t->recado_ms = PERDEU_MS;

    int parado = m->causa || m->concluida;
    som_motor(parado ? MOTOR_DESLIGADO : m->sargento.propulsor ? MOTOR_ANDANDO : m->jateando ? MOTOR_PARADO : MOTOR_DESLIGADO);
    if (p->jogador[p->vez].pontos > t->recorde)
        t->recorde = p->jogador[p->vez].pontos;
}

static void desenhar_partida(const Telas *t)
{
    const Jogador *j = quem(t);
    const Painel p = {
        .jogador = t->fluxo.partida.n > 1 ? t->fluxo.quem + 1 : 0, .capacete = cor_jogador[t->fluxo.quem],
        .vidas = j->vidas, .pontos = j->pontos, .recorde = t->recorde
    };
    desenho_jogo(&j->missao, &p, t->tempo_ms, t->recado);
}

static void pausa(const Telas *t)
{
    const int cx = VISTA_X + VISTA_PX / 2;
    desenhar_partida(t);
    tela_caixa(cx, 240, 300, 130, COR_CAIXA, COR_BORDA);
    tela_texto(cx - tela_largura_texto(3, "Pausa") / 2, 190, 3, COR_DESTAQUE, "Pausa");
    tela_texto(cx - tela_largura_texto(TEXTO_ESCALA, "+ continua") / 2, 236, TEXTO_ESCALA, COR_TEXTO, "+ continua");
    tela_texto(cx - tela_largura_texto(TEXTO_ESCALA, "1 sai para o título") / 2, 266, TEXTO_ESCALA, COR_TEXTO,
               "1 sai para o título");
}

/* ---------- entre um jogo e outro ---------- */

static void cabecalho(const Telas *t, const char *texto)
{
    tela_limpar(COR_FUNDO);
    tela_texto_centralizado(48, 4, COR_DESTAQUE, texto);
    if (t->fluxo.partida.n > 1) {
        char linha[24];
        snprintf(linha, sizeof linha, "Jogador %d", t->fluxo.quem + 1);
        tela_texto_centralizado(100, TEXTO_ESCALA, cor_jogador[t->fluxo.quem], linha);
    }
}

/* Nome à esquerda e valor à direita, numa coluna no meio da tela. */
static void conta(int y, const char *nome, const char *valor, uint32_t cor)
{
    tela_texto(120, y, TEXTO_ESCALA, COR_TEXTO_FRACO, nome);
    tela_texto(520 - tela_largura_texto(TEXTO_ESCALA, valor), y, TEXTO_ESCALA, cor, valor);
}

static void conta_numero(int y, const char *nome, int valor, uint32_t cor)
{
    char texto[16];
    snprintf(texto, sizeof texto, "%d", valor);
    conta(y, nome, texto, cor);
}

static void rodape(const char *texto)
{
    tela_texto_centralizado(424, TEXTO_ESCALA, COR_TEXTO_FRACO, texto);
}

static void inicio(const Telas *t)
{
    const Missao *m = &quem(t)->missao;
    const DadosMissao *d = missao_dados(m->numero);
    char linha[48];
    snprintf(linha, sizeof linha, "Missão %d", m->numero);
    cabecalho(t, linha);
    tela_texto_centralizado(136, 4, COR_TEXTO, d->nome);
    tela_texto_centralizado(186, TEXTO_ESCALA, COR_TEXTO_FRACO, d->enchente ? "Enchente" : "Morro");
    snprintf(linha, sizeof linha, d->pessoas > 1 ? "Resgate %d pessoas e o caramelo" : "Resgate %d pessoa e o caramelo", d->pessoas);
    tela_texto_centralizado(222, TEXTO_ESCALA, COR_TEXTO, linha);
    desenho_sargento(TELA_LARGURA / 2 - 22, 256, 4, 1, 1, cor_jogador[t->fluxo.quem], t->tempo_ms);
    tela_texto_centralizado(320, TEXTO_ESCALA, COR_TEXTO, "Cima: voa   Baixo: desce rápido");
    tela_texto_centralizado(346, TEXTO_ESCALA, COR_TEXTO, "2: jato, abre entulho e espanta bicho");
    tela_texto_centralizado(372, TEXTO_ESCALA, COR_TEXTO, "1: carga, explode em 2 s: afaste-se!");
    rodape("2 começa");
}

static void troca(const Telas *t)
{
    const Jogador *j = quem(t);
    cabecalho(t, "Sua vez!");
    desenho_sargento(TELA_LARGURA / 2 - 44, 150, 8, 1, 0, cor_jogador[t->fluxo.quem], 0);
    conta_numero(256, "Missão", j->missao.numero, COR_TEXTO);
    conta_numero(284, "Vidas", j->vidas, COR_TEXTO);
    conta_numero(312, "Pontos", j->pontos, COR_DESTAQUE);
    rodape("2 começa");
}

static void fim_missao(const Telas *t)
{
    const Jogador *j = quem(t);
    const Missao *m = &j->missao;
    char linha[16];
    cabecalho(t, "Missão cumprida!");
    snprintf(linha, sizeof linha, "%d de %d", m->n_salvas, m->mapa.n_pessoas);
    conta(144, "Pessoas", linha, COR_TEXTO);
    conta(172, "Caramelo", m->caramelo ? "a salvo" : "ficou para trás", m->caramelo ? COR_CARAMELO : COR_TEXTO_FRACO);
    conta_numero(208, "Resgates e barreiras", m->pontos, COR_TEXTO);
    conta_numero(236, "Bateria que sobrou", m->bonus_bateria, COR_TEXTO);
    conta_numero(264, "Cargas que sobraram", m->bonus_cargas, COR_TEXTO);
    conta_numero(300, "Total da missão", missao_total(m), COR_DESTAQUE);
    conta_numero(328, "Pontos", j->pontos, COR_DESTAQUE);
    rodape("2 continua");
}

static void resultado(const Telas *t, const char *titulo_, const char *embaixo)
{
    const Jogador *j = quem(t);
    cabecalho(t, titulo_);
    conta_numero(180, "Pontos", j->pontos, COR_DESTAQUE);
    conta_numero(208, "Recorde", t->recorde, COR_TEXTO);
    conta_numero(236, "Pessoas resgatadas", j->pessoas + j->missao.n_salvas, COR_TEXTO);
    conta_numero(264, "Caramelos", partida_caramelos(j), COR_CARAMELO);
    rodape(embaixo);
}

static void placar(const Telas *t)
{
    Classificado c[MAX_JOGADORES];
    int n = partida_ranking(&t->fluxo.partida, c);
    tela_limpar(COR_FUNDO);
    tela_texto_centralizado(48, 4, COR_DESTAQUE, "Placar final");
    for (int i = 0; i < n; i++) {
        char nome[24], pontos[16];
        snprintf(nome, sizeof nome, "%dº Jogador %d", c[i].posicao, c[i].jogador + 1);
        snprintf(pontos, sizeof pontos, "%d", t->fluxo.partida.jogador[c[i].jogador].pontos);
        tela_texto(120, 160 + i * 44, TEXTO_ESCALA, cor_jogador[c[i].jogador], nome);
        tela_texto(520 - tela_largura_texto(TEXTO_ESCALA, pontos), 160 + i * 44, TEXTO_ESCALA, COR_TEXTO, pontos);
    }
    rodape("2 volta ao título");
}

/* ---------- um quadro ---------- */

static void botoes(Telas *t, unsigned b, int dt)
{
    Fluxo *f = &t->fluxo;
    switch (f->tela) {
    case T_TITULO:
        break;                                       /* em titulo() */
    case T_JOGO:
        if (b & BOTAO_MAIS) {
            som_motor(MOTOR_DESLIGADO);
            som_tocar(SOM_PAUSA);
            f->tela = T_PAUSA;
        } else
            avancar_jogo(t, b, dt);
        break;
    case T_PAUSA:
        if (b & (BOTAO_MAIS | BOTAO_2)) {
            som_tocar(SOM_PAUSA);
            f->tela = T_JOGO;
        } else if (b & BOTAO_1) {
            som_tocar(SOM_MENU);
            f->tela = T_TITULO;
        }
        break;
    default:
        if (b & BOTAO_2) {
            som_tocar(SOM_CONFIRMAR);
            fluxo_confirmar(f);
        } else if (f->tela == T_GAME_OVER && f->partida.n == 1 && (b & BOTAO_1)) {
            som_tocar(SOM_MENU);
            f->tela = T_TITULO;
        }
        break;
    }
}

void telas_quadro(Telas *t, unsigned apertou, int dt)
{
    const TelaId antes = t->fluxo.tela;
    t->tempo_ms += dt;
    if (antes == T_TITULO)
        titulo(t, apertou);
    else
        botoes(t, apertou, dt);
    if (t->fluxo.tela != antes) {                    /* a nova é desenhada já neste quadro */
        t->tempo_ms = 0;
        t->jato_solto = 0;
    }

    switch (t->fluxo.tela) {
    case T_TITULO:
        if (antes != T_TITULO) titulo(t, 0);
        break;
    case T_INICIO:       inicio(t); break;
    case T_JOGO:         desenhar_partida(t); break;
    case T_PAUSA:        pausa(t); break;
    case T_TROCA:        troca(t); break;
    case T_FIM_MISSAO:   fim_missao(t); break;
    case T_GAME_OVER:
        resultado(t, "Fim de jogo", t->fluxo.partida.n == 1 ? "2 tenta de novo   1 título" : "2 continua");
        break;
    case T_ENCERRAMENTO: resultado(t, "De volta ao quartel!", "2 continua"); break;
    case T_PLACAR:       placar(t); break;
    case N_TELAS:        break;
    }
}
