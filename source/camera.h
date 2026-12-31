/* Câmera: só se move na vertical. C puro, sem nada do Wii. */
#ifndef CAMERA_H
#define CAMERA_H

/* Topo da área visível, em pixels do mapa. O alvo fica a CAMERA_PCT da altura
   da vista, sem passar do começo nem do fim do mapa. */
int camera_topo(int alvo_y, int altura_blocos);

#endif
