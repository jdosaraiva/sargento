#include "fluxo.h"

void fluxo_comecar(Fluxo *f, int n_jogadores)
{
    partida_iniciar(&f->partida, n_jogadores);
    f->quem = 0;
    f->tela = T_INICIO;
}

/* Quem jogava saiu da partida: entra o próximo, ou acabou para todos. */
static void proximo_jogador(Fluxo *f)
{
    if (f->partida.vez < 0) {
        f->tela = f->partida.n > 1 ? T_PLACAR : T_TITULO;
        return;
    }
    f->quem = f->partida.vez;
    f->tela = T_TROCA;
}

void fluxo_perdeu(Fluxo *f)
{
    partida_perder_vida(&f->partida);
    if (!partida_ainda_joga(&f->partida, f->quem))
        f->tela = T_GAME_OVER;
    else if (f->partida.vez != f->quem)
        proximo_jogador(f);
    else
        f->tela = T_JOGO;                 /* só ele joga: segue direto */
}

void fluxo_concluiu(Fluxo *f)
{
    f->tela = T_FIM_MISSAO;
}

void fluxo_confirmar(Fluxo *f)
{
    switch (f->tela) {
    case T_TROCA:
        f->tela = T_JOGO;
        break;
    case T_INICIO:
        f->tela = T_JOGO;
        break;
    case T_FIM_MISSAO:
        if (!partida_proxima_missao(&f->partida)) {
            partida_encerrar_participacao(&f->partida);
            f->tela = T_ENCERRAMENTO;
        } else if (partida_passar_vez(&f->partida) != f->quem)
            proximo_jogador(f);           /* cada um joga uma missão por vez */
        else
            f->tela = T_INICIO;
        break;
    case T_GAME_OVER:
        if (partida_continuar(&f->partida))
            f->tela = T_INICIO;
        else
            proximo_jogador(f);
        break;
    case T_ENCERRAMENTO:
        proximo_jogador(f);
        break;
    case T_PLACAR:
        f->tela = T_TITULO;
        break;
    case T_TITULO:
    case T_JOGO:
    case T_PAUSA:
    case N_TELAS:
        break;
    }
}
