/* No lugar da TV, dos Wiimotes e do som: guardam o que as telas fizeram. */
#ifndef FALSOS_H
#define FALSOS_H

extern int      falso_textos;            /* textos desenhados desde falso_limpar */
extern int      falso_fora_da_margem;    /* textos perto demais da borda */
extern int      falso_fora_da_tela;      /* retângulos fora da imagem */
extern unsigned falso_segurados[4];      /* o que controle_segura responde */

void falso_limpar(void);
int  falso_viu(const char *texto);       /* algum texto igual foi desenhado? */

#endif
