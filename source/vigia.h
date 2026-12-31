/* Vigia: uma linha de execução à parte, de prioridade maior que a do jogo.
 * Se o jogo para de desenhar, ela mostra na TV e grava no diário em que passo
 * parou, e desliga o Wii. Também atende o botão de desligar do console. */
#ifndef VIGIA_H
#define VIGIA_H

typedef enum {
    PASSO_QUADRO = 1, PASSO_WIIMOTE, PASSO_DESENHO, PASSO_SOM,
    PASSO_RECORDE, PASSO_GPU, PASSO_COPIA, PASSO_TV
} Passo;

void vigia_iniciar(void);           /* depois de o vídeo estar pronto */
void vigia_passo(Passo p);          /* o que o jogo vai fazer agora */
void vigia_desligar(void);          /* antes de sair do jogo */

#endif
