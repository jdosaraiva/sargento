#include "camera.h"
#include "config.h"

int camera_topo(int alvo_y, int altura_blocos)
{
    int topo = alvo_y + BLOCO_PX / 2 - VISTA_PX * CAMERA_PCT / 100;
    int maximo = altura_blocos * BLOCO_PX - VISTA_PX;
    if (topo > maximo) topo = maximo;
    return topo < 0 ? 0 : topo;
}
