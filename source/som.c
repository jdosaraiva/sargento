#include "som.h"
#include "config.h"
#include "diario.h"
#include "mistura.h"

#include <gccore.h>
/* O próprio aesndlib.h converte tipos de callback; com -Wextra isso vira aviso. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-function-type"
#include <aesndlib.h>
#pragma GCC diagnostic pop
#include <malloc.h>

/* Vozes da mistura: efeitos, motor e música. */
enum { VOZ_MOTOR = SOM_VOZES, VOZ_MUSICA };
_Static_assert(VOZ_MUSICA + MUSICA_VOZES <= MISTURA_VOZES, "faltam vozes na mistura");

/* A aesnd copia 1.152 bytes por vez e completa com silêncio o que faltar:
   cada parte tem exatamente esse tamanho. */
#define PARTE_AMOSTRAS (SOM_TAXA / 1000 * SOM_PARTE_MS)
#define PARTE_BYTES    (PARTE_AMOSTRAS * (int)sizeof(int16_t))
#define N_PARTES       8
_Static_assert(PARTE_BYTES == 1152, "a parte tem de ser do tamanho do buffer da aesnd");

static int16_t *amostras[N_SONS];
static int      tamanho[N_SONS];
static int16_t *notas[MUSICA_MAX_TIMBRES];
static int      tamanho_nota[MUSICA_MAX_TIMBRES];
static EstadoMotor motor;
static int      proxima, proxima_nota;
static int      ligado, tocando;

static AESNDPB *voz;
static int16_t  partes[N_PARTES][PARTE_AMOSTRAS] ATTRIBUTE_ALIGN(32);
static int16_t  silencio[PARTE_AMOSTRAS] ATTRIBUTE_ALIGN(32);
static vu32     misturadas, entregues;      /* partes, desde o começo */

/* Roda na interrupção de áudio: só aponta a próxima parte, sem contas. */
static void pedir_parte(AESNDPB *pb, u32 estado)
{
    if (estado != VOICE_STATE_STREAM)
        return;
    if (entregues != misturadas) {
        AESND_SetVoiceBuffer(pb, partes[entregues % N_PARTES], PARTE_BYTES);
        entregues++;
    } else
        AESND_SetVoiceBuffer(pb, silencio, PARTE_BYTES);   /* o jogo atrasou */
}

void som_iniciar(void)
{
    diario("som: AESND_Init");
    AESND_Init();
#if SEM_SOM
    diario("som: desligado nesta versao");
    return;
#endif
    diario("som: gerando efeitos");

    for (int s = 0; s < N_SONS; s++) {
        int n = efeitos_amostras((Som)s);
        amostras[s] = memalign(32, (size_t)n * sizeof(int16_t));
        if (!amostras[s])
            continue;
        efeitos_gerar((Som)s, amostras[s]);
        tamanho[s] = n;
    }

    int n = musica_preparar();
    unsigned memoria = 0;
    diario("som: gerando %d notas", n);
    for (int i = 0; i < n; i++) {
        int k = musica_timbre_amostras(i);
        notas[i] = memalign(32, (size_t)k * sizeof(int16_t));
        if (!notas[i])
            continue;
        musica_timbre_gerar(i, notas[i]);
        tamanho_nota[i] = k;
        memoria += (unsigned)k * sizeof(int16_t);
    }
    diario("som: notas prontas, %u KB", memoria / 1024);

    diario("som: alocando a voz");
    voz = AESND_AllocateVoice(pedir_parte);
    diario("som: AESND_Pause(false)");
    AESND_Pause(false);
    ligado = voz != NULL;
    diario("som: pronto");
}

void som_atualizar(void (*antes)(int ms))
{
    if (!ligado)
        return;
    while (misturadas - entregues < SOM_PARTES_PRONTAS) {
        int16_t *p = partes[misturadas % N_PARTES];
        antes(SOM_PARTE_MS);
        mistura_gerar(p, PARTE_AMOSTRAS);
        DCFlushRange(p, PARTE_BYTES);
        misturadas++;
    }
    if (!tocando) {                    /* a voz nunca mais para nem muda */
        tocando = 1;
        AESND_SetVoiceStream(voz, true);
        AESND_SetVoiceVolume(voz, 255, 255);
        AESND_PlayVoice(voz, VOICE_MONO16, silencio, PARTE_BYTES, SOM_TAXA, 0, true);
    }
}

void som_tocar(Som s)
{
    if (!ligado || (int)s < 0 || (int)s >= N_SONS || !amostras[s])
        return;
    mistura_tocar(proxima, amostras[s], tamanho[s], SOM_VOLUME, MISTURA_NORMAL, 0, 0);
    proxima = (proxima + 1) % SOM_VOZES;
}

void som_nota(const EventoMusica *e)
{
    if (!ligado || e->timbre < 0 || e->timbre >= MUSICA_MAX_TIMBRES || !notas[e->timbre])
        return;
    mistura_tocar(VOZ_MUSICA + proxima_nota, notas[e->timbre], tamanho_nota[e->timbre],
                  MUSICA_VOLUME * e->volume / 100, MISTURA_NORMAL,
                  e->atraso_ms * (SOM_TAXA / 1000), 0);
    proxima_nota = (proxima_nota + 1) % MUSICA_VOZES;
}

void som_calar_musica(void)
{
    for (int i = 0; i < MUSICA_VOZES; i++)
        mistura_parar(VOZ_MUSICA + i);
}

void som_motor(EstadoMotor e)
{
    if (!ligado || e == motor || !amostras[SOM_MOTOR])
        return;
    uint32_t passo = MISTURA_NORMAL / 100 * (e == MOTOR_ANDANDO ? MOTOR_PCT_ANDANDO : MOTOR_PCT);
    if (e == MOTOR_DESLIGADO)
        mistura_parar(VOZ_MOTOR);
    else if (motor == MOTOR_DESLIGADO)
        mistura_tocar(VOZ_MOTOR, amostras[SOM_MOTOR], tamanho[SOM_MOTOR], MOTOR_VOLUME, passo, 0, 1);
    else
        mistura_passo(VOZ_MOTOR, passo);
    motor = e;
}

void som_encerrar(void)
{
    if (!ligado)
        return;
    AESND_Pause(true);
    AESND_FreeVoice(voz);
    ligado = 0;
}
