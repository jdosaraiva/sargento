/* S@rgento: abertura do Wii e laço principal. O que aparece e o que os botões
 * fazem está em telas.c, que não usa nada do console. */
#include <stdio.h>
#include <sys/iosupport.h>
#include <sys/stat.h>
#include <fat.h>
#include <dvm.h>
#include <gccore.h>

#include "config.h"
#include "tela.h"
#include "controle.h"
#include "som.h"
#include "telas.h"
#include "diario.h"
#include "recorde.h"
#include "vigia.h"

static Telas  telas;
static int    recorde_salvo;           /* o que está no cartão */
static Musica musica;

/* Chamada pelo som a cada parte misturada: o ritmo não depende dos quadros. */
static void tocar_musica(int dt)
{
    EventoMusica ev[MUSICA_MAX_EVENTOS * 4];
    if (telas.fluxo.tela != T_TITULO)        /* no jogo, sem música: o tema vem na etapa 6 */
        return;
    int n = musica_avancar(&musica, dt, ev, MUSICA_MAX_EVENTOS * 4);
    for (int i = 0; i < n; i++)
        som_nota(&ev[i]);
}

/* Medida de desempenho: vai para o diário ao sair do jogo, nunca no meio
   dele, porque gravar no cartão demora. */
static unsigned medida_quadros, medida_total_ms, medida_pior_ms;

static void medir_quadro(unsigned ms)
{
    medida_quadros++;
    medida_total_ms += ms;
    if (ms > medida_pior_ms)
        medida_pior_ms = ms;
}

static void gravar_medida(void)
{
    if (medida_quadros)
        diario("jogo: %u quadros em %u ms, pior quadro %u ms",
               medida_quadros, medida_total_ms, medida_pior_ms);
    medida_quadros = medida_total_ms = medida_pior_ms = 0;
}

static void salvar_recorde(void)
{
    if (telas.recorde <= recorde_salvo)
        return;
    recorde_salvo = telas.recorde;           /* sem cartão, não fica tentando a cada quadro */
    if (FindDevice("sd:") < 0)         /* sem cartão, a mkdir da biblioteca quebra o Wii */
        return;
    int ok = recorde_gravar(RECORDE_ARQUIVO, telas.recorde);
    if (!ok) {                         /* o jogo pode ter vindo de outra pasta */
        mkdir("sd:/apps", 0777);
        mkdir(RECORDE_PASTA, 0777);
        ok = recorde_gravar(RECORDE_ARQUIVO, telas.recorde);
    }
    diario("recorde %d: %s", telas.recorde, ok ? "gravado" : "nao gravou (sem cartao?)");
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;

    /* No Wii de verdade a GRRLIB_Init travava (tela preta) quando era a
       primeira a mexer no vídeo. Com esta preparação antes (vídeo, cartão,
       Wiimotes, som, discos, GX e FreeType, na mesma ordem do diagnóstico
       que funcionou), o jogo abre. O diário grava os passos em log.txt. */
    diario_tela();
    diario("1 cartao SD (fatInitDefault)");
    int sd = fatInitDefault();
    diario("  cartao SD: %s", sd ? "ok" : "falhou");
    diario("2 Wiimotes (WPAD_Init)");
    controle_iniciar();
    diario("3 som (AESND)");
    som_iniciar();
    /* Os passos da GRRLIB_Init que só existem no console de verdade. */
    diario("4 formato da tela (CONF_GetAspectRatio)");
    int aspecto = CONF_GetAspectRatio();
    diario("  formato: %s", aspecto == CONF_ASPECT_16_9 ? "16:9" : "4:3");
    diario("5 registrador do Wii U (0xCD8005A0)");
    unsigned reg = *(volatile u32 *)0xCD8005A0;
    diario("  valor: %08X (%s)", reg, (reg >> 16) == 0xCAFE ? "Wii U" : "Wii");
    diario("6 discos SD/USB (dvmInitDefault)");
    int discos = dvmInitDefault();
    diario("  discos: %s", discos ? "ok" : "falhou");
    diario_testar_video();
    diario("11 graficos (GRRLIB_Init) em 5 segundos...");
    diario_esperar(5);
    diario_fim_tela();
    if (tela_iniciar() != 0) {
        diario("main: tela falhou, saindo");
        return 1;
    }
    diario("main: laço principal");
    recorde_salvo = recorde_ler(RECORDE_ARQUIVO);
    diario("recorde lido: %d", recorde_salvo);
    telas_iniciar(&telas, recorde_salvo);
    vigia_iniciar();

    uint32_t antes = tela_tempo_ms();
    unsigned quadros = 0;
    int ultima_tela = -1;
    for (;;) {
        quadros++;
        vigia_passo(PASSO_QUADRO);
#ifdef TRAVA_TESTE
        if (quadros == 200) { vigia_passo(TRAVA_TESTE); for (;;) ; }
#endif
        if (quadros <= 3 || quadros == 60 || quadros == 300 || quadros == 900)
            diario("main: quadro %u", quadros);
        uint32_t agora = tela_tempo_ms();
        int dt = (int)(agora - antes);
        antes = agora;
        const TelaId atual = telas.fluxo.tela;
        if ((int)atual != ultima_tela) {
            gravar_medida();
            diario("quadro %u: tela %s", quadros, telas_nome(atual));
            if (atual != T_JOGO && atual != T_PAUSA)     /* gravar demora: nunca no meio da missão */
                salvar_recorde();
            som_calar_musica();
            if (atual == T_TITULO)
                musica_iniciar(&musica, MUS_TITULO);
            ultima_tela = (int)atual;
        } else if (quadros > 1)
            medir_quadro((unsigned)dt);
        if (dt > PASSO_MAX_MS) dt = PASSO_MAX_MS;

        vigia_passo(PASSO_WIIMOTE);
        controle_atualizar();
        vigia_passo(PASSO_DESENHO);
        if (controle_apertou_qualquer() & BOTAO_HOME)
            break;
        telas_quadro(&telas, controle_apertou_qualquer(), dt);
        vigia_passo(PASSO_SOM);
        som_atualizar(tocar_musica);
        tela_mostrar();
    }

    vigia_desligar();
    gravar_medida();
    salvar_recorde();
    diario("main: HOME, saindo no quadro %u", quadros);
    som_encerrar();
    tela_encerrar();
    return 0;
}
