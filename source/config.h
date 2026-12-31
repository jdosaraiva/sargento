/* Todos os números ajustáveis do S@rgento. */
#ifndef CONFIG_H
#define CONFIG_H

/* Tela */
#define TELA_LARGURA      640
#define TELA_ALTURA       480
/* As TVs cortam as bordas da imagem (overscan): nada importante, nem texto,
   fica a menos de MARGEM_PX da borda. */
#define MARGEM_PX          20

/* Texto: cada caractere ocupa 6 x 10 pontos da fonte, multiplicados pela escala. */
#define TEXTO_ESCALA       2
#define TITULO_ESCALA      8

/* Mapa e área visível: o mapa tem a largura da vista, e a câmera só sobe e desce. */
#define BLOCO_PX           22
#define VISTA_BLOCOS       20      /* 20 x 20 blocos na tela */
#define VISTA_PX          (VISTA_BLOCOS * BLOCO_PX)              /* 440 */
#define VISTA_X           MARGEM_PX
#define VISTA_Y           MARGEM_PX

/* Painel lateral: o texto vai de PAINEL_X até a margem direita (11 letras) */
#define PAINEL_X          (VISTA_X + VISTA_PX + MARGEM_PX)       /* 480 */
#define PAINEL_L          (TELA_LARGURA - MARGEM_PX - PAINEL_X)  /* 140 */

/* Mapas e câmera */
#define MAPA_L            VISTA_BLOCOS
#define MAPA_A_MAX        120      /* blocos */
#define MAX_PESSOAS         5
#define MAX_EXTRAS          3      /* baterias extras por mapa */
#define MAX_BARREIRAS      12
#define CAMERA_PCT         40      /* altura do sargento na vista, em %: sobra mais para baixo */

/* Missões: { nome, enchente, altura, pessoas, bateria, água em centésimos de bloco/s } */
#define N_MISSOES          12
#define TABELA_MISSOES { \
    { "Escadaria",    0,  40, 1,  90,  0 }, { "Rua alagada", 1,  40, 2,  90, 40 }, \
    { "Beco",         0,  60, 1,  90,  0 }, { "Sobrado",     1,  60, 2, 100, 50 }, \
    { "Galeria",      0,  60, 2,  90,  0 }, { "Escola",      1,  60, 3,  95, 60 }, \
    { "Encosta",      0,  80, 2,  95,  0 }, { "Hospital",    1,  80, 3, 100, 70 }, \
    { "Túnel",        0,  80, 2,  90,  0 }, { "Prédio",      1, 100, 4, 110, 80 }, \
    { "Pedreira",     0, 100, 3,  95,  0 }, { "Barragem",    1, 120, 5, 120, 90 } }

/* Movimento. Velocidades em centésimos de bloco por segundo. */
#define PASSOS_S           60      /* passos da física por segundo, fixos */
#define VEL_ANDAR         500
#define VEL_SUBIR         400
#define VEL_CAIR          800
#define SARGENTO_L_PCT     72      /* tamanho do sargento, em % de um bloco */
#define SARGENTO_A_PCT     90

/* Ajuste do voo, escolhido no Wii em 31/12/2026 (o "Equilibrado").
 * Acelerações: quanto a velocidade muda a cada passo (1/60 s), em centésimos
 * de bloco por segundo. Maior = responde mais rápido.
 *   { chão: acelera, freia, ar: acelera, freia,
 *     propulsor, queda, queda com "para baixo", demora para sair do chão (ms),
 *     tolerância nas quinas (% de um bloco) } */
#define AJUSTE_VOO { 60, 70,   36, 24,   30, 16, 44,   300, 30 }

/* Jato d'água e cargas */
#define JATO_BLOCOS         4      /* alcance */
#define JATO_BARREIRA_MS 4000      /* somados, mesmo soltando o botão */
#define CARGAS              5      /* por missão */
#define CARGA_MS         2000      /* até detonar */
#define CARGA_BLOCOS        2      /* abre barreiras e machuca até esta distância */
#define CARGA_LONGE         4      /* não arma a menos disto de uma vítima */

/* Bichos: velocidades em centésimos de bloco por segundo */
#define MAX_BICHOS          8
#define ESCORPIAO_VEL     150
#define MORCEGO_VEL       300
#define MORCEGO_BLOCOS      4      /* voa até este tanto para cada lado */
#define PERIGO_LONGE        4      /* distância mínima do começo e dos pontos de volta */

/* Partida */
#define VIDAS_INICIAIS      3
#define PROTECAO_MS      2000      /* depois de perder uma vida */

/* Pontos */
#define PONTOS_CARAMELO  2000
#define PONTOS_PESSOA    1000
#define PONTOS_CARGA      100      /* por carga que sobrou */
#define PONTOS_BARREIRA    50
#define PONTOS_PERIGO      50      /* fogo apagado ou bicho espantado */
#define PONTOS_BATERIA     10      /* por unidade que sobrou */

/* Bateria */
#define BATERIA_EXTRA      30      /* unidades */
#define GASTO_NORMAL        1      /* unidades por segundo */
#define GASTO_PROPULSOR     2
#define BATERIA_AVISO      15      /* a barra pisca e o aviso toca */
#define BATERIA_FIM         5      /* ...e toca de novo a cada unidade */

/* Recorde, no cartão SD */
#define RECORDE_PASTA     "sd:/apps/sargento"
#define RECORDE_ARQUIVO   RECORDE_PASTA "/recorde.txt"

#define MAX_JOGADORES       4

/* Tempos, em milissegundos */
#define PASSO_MAX_MS      100      /* teto do tempo de um quadro (evita saltos) */
#define PERDEU_MS        1400      /* tudo parado, o sargento pisca */
#define VENCEU_MS        1800      /* a última pessoa sobe pelo cabo */
#define RESGATE_MS       1500      /* a subida pelo cabo */
#define EXPLOSAO_MS       350
#define FUGA_MS           500      /* o bicho espantado sumindo */
#define RECADO_MS        1300      /* "Longe das vítimas!" e outros recados curtos */

/* Som */
#define SEM_SOM             0      /* 1 = versão muda, para separar problema de som */
#define SOM_TAXA        48000      /* amostras por segundo: a do Wii, sem conversão */
#define SOM_PARTE_MS       12      /* o som é misturado em partes deste tamanho */
#define SOM_PARTES_PRONTAS  3      /* folga contra quadro lento; mais = som mais atrasado */
#define SOM_AMPLITUDE    9000      /* pico das ondas dos efeitos (máximo 32767) */
#define SOM_VOLUME        200      /* volume dos efeitos, 0 a 255 */
#define SOM_VOZES           4      /* efeitos que podem tocar ao mesmo tempo */
#define MUSICA_VOLUME     150      /* abaixo dos efeitos, 0 a 255 */
#define MUSICA_VOZES       12      /* notas que podem soar ao mesmo tempo */
#define MUSICA_GANHO_MELODIA    3450   /* o volume de um instrumento contra o outro */
#define MUSICA_GANHO_CAVAQUINHO 3100
#define MUSICA_GANHO_BAIXO      3400
#define MUSICA_GANHO_PANDEIRO   6700
#define MOTOR_VOLUME       34      /* contínuo, bem baixo; 0 desliga */
#define MOTOR_PCT          81      /* parado ou sem gasolina; mais alto = mais agudo */
#define MOTOR_PCT_ANDANDO 125

/* Cores (0xRRGGBB) */
#define COR_FUNDO         0x101820
#define COR_TEXTO         0xF0F0F0
#define COR_TEXTO_FRACO   0x8090A0
#define COR_DESTAQUE      0xFFB020

#define COR_CAIXA         0x0A0F14
#define COR_BORDA         0x607080

/* Título: o morro ao anoitecer */
#define COR_CEU           0x182848
#define COR_LUA           0xE8E8F0
#define COR_MORRO         0x24302C
#define COR_CASA_1        0xA85C40
#define COR_CASA_2        0x5078A0
#define COR_CASA_3        0xB89048
#define COR_JANELA        0xF0D890

/* Mapa */
#define COR_AR            0x1C2A44
#define COR_AR_DETALHE    0x24344F
#define COR_TERRA         0x5C4434
#define COR_TERRA_CLARA   0x7C6048
#define COR_TIJOLO        0xA85C40
#define COR_TIJOLO_JUNTA  0x7C4030
#define COR_CONCRETO      0x8C9098
#define COR_CONCRETO_LUZ  0xB8BCC4
#define COR_ENTULHO       0x786850
#define COR_PAINEL        0x0C1218
#define COR_BATERIA       0x50C860
#define COR_BATERIA_BAIXA 0xF04830
#define COR_PESSOA        0xE05890
#define COR_CALCA         0x3858A0
#define COR_CABELO        0x402818
#define COR_CARAMELO      0xD89040
#define COR_CARAMELO_ESC  0x8C5420
#define COR_JATO          0x60B0F0
#define COR_JATO_LUZ      0xC0E4FF
#define COR_CARGA         0xE04030
#define COR_EXPLOSAO      0xFFC040
#define COR_CABO          0xE0E0E0
#define COR_ESCORPIAO     0xC04828
#define COR_MORCEGO       0x9068C0

/* Sargento */
#define COR_ROSTO         0xE8C098
#define COR_UNIFORME      0xC89030
#define COR_FAIXA         0xF0F060
#define COR_MOCHILA       0x90A0B0
#define COR_CHAMA         0xFF8C1A
#define COR_CONTORNO      0x181818

/* Cores do capacete: verde, azul, amarelo, vermelho */
#define COR_JOGADOR_1     0x40C040
#define COR_JOGADOR_2     0x4080FF
#define COR_JOGADOR_3     0xF0D020
#define COR_JOGADOR_4     0xE04040

#endif
