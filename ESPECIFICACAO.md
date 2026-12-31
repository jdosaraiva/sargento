# Especificação do S@rgento para Wii

Cópia da especificação de 31/12/2026. Original: https://claude.ai/artifact/7o5UXtepEUXC7HRRVT5urp

## Visão geral

Em S@rgento, o sargento S@raiva, do Corpo de Bombeiros, usa uma mochila voadora experimental para resgatar moradores no morro e na enchente. É um jogo 2D de ação e exploração, de 1 a 4 jogadores em revezamento. A inspiração é o H.E.R.O., com nome, personagem, mapas, gráficos e sons próprios.

- **Morro:** o sargento desce até as vítimas, abrindo caminho e economizando bateria.
- **Enchente:** o sargento sobe com a água atrás dele, resgatando quem encontrar, até o helicóptero.
- **Duração:** 12 missões, alternando morro e enchente, com final de verdade.
- **Tom:** heroico e leve. Todas as vítimas se salvam sempre, e o jogo nunca mostra feridos nem mortos.

Os números são valores iniciais, para ajustar jogando. Devem ficar juntos em um único arquivo de configuração no código.

Na tela, o nome aparece sempre como S@rgento; em pastas e arquivos, como `sargento`, sem o @.

**Fora desta versão:** versão web, ranking online, fases sorteadas e dois jogadores ao mesmo tempo.

## Regras do jogo

### Movimento

- **Andar:** 5 blocos por segundo, no chão ou no ar.
- **Voar:** segurar para cima liga o propulsor, que leva 0,3 segundo para tirar o sargento do chão e sobe a 4 blocos por segundo.
- **Cair:** soltar o botão faz o sargento descer, até o limite de 8 blocos por segundo. Queda não machuca.

### Bateria

- Gasta 1 unidade por segundo, ou 2 com o propulsor ligado.
- Zerada, custa uma vida.
- Cada mapa tem baterias extras, de 30 unidades cada.

### Jato d’água

- Sai na direção em que o sargento olha, com alcance de 4 blocos, enquanto o botão estiver apertado.
- Apaga fogo em 1 segundo e espanta bichos na hora.
- Abre uma barreira em 4 segundos. É lento de propósito: garante que ninguém fique preso sem cargas.

### Cargas de demolição

- São 5 por missão. A carga fica no chão e detona em 2 segundos.
- Abre as barreiras a até 2 blocos. O sargento perde uma vida se estiver nessa distância.
- Perto de uma vítima, a menos de 4 blocos, a carga não arma e toca um aviso.

### Vítimas

- Encostar na vítima faz o resgate: ela sobe pelo cabo do helicóptero, em segurança.
- Na enchente, se a água chegar antes do sargento, um bote busca a vítima. Ela se salva, mas não rende pontos.
- Cada missão tem um **cachorro caramelo**, fora do caminho principal. O resgate dele é opcional.

### Fim da missão

- No morro, a missão termina ao resgatar a última pessoa. O caramelo só conta se for resgatado antes.
- Na enchente, termina ao chegar ao helicóptero, no topo, mesmo que falte alguém.

### Vidas

- São 3 por partida.
- Depois de perder uma, o sargento volta ao lugar do último resgate, ou ao começo da missão, com a bateria cheia.
- Resgates, barreiras abertas e cargas gastas continuam como estavam. Na enchente, a água recua para 10 blocos abaixo dele.

### Continuar após o game over

- No modo de 1 jogador, dá para continuar da missão em que parou, quantas vezes quiser.
- A missão recomeça do início, com 3 vidas e pontuação zerada.
- No multiplayer não há continuação.

### Pontos

| O que vale | Pontos |
| --- | --- |
| Caramelo resgatado | 2.000 |
| Pessoa resgatada | 1.000 |
| Carga que sobrou | 100 |
| Barreira aberta | 50 |
| Fogo apagado ou bicho espantado | 50 |
| Unidade de bateria que sobrou | 10 |

A bateria e as cargas que sobram contam só no fim da missão.

## Perigos

Todo perigo dá um aviso antes de machucar. Encostar em fogo, fio ligado ou bicho custa uma vida.

| Perigo | Como funciona | Como passar |
| --- | --- | --- |
| Água | Sobe sem parar na enchente, a partir de 5 segundos de missão | Voar; dentro dela, há 3 segundos de fôlego antes de perder a vida |
| Fogo | Fica parado num bloco e não se espalha | Apagar com o jato |
| Fio solto | Fica 2 segundos ligado e 1,5 desligado, com faísca antes de ligar | Esperar a hora; o jato não ajuda |
| Escorpião | Anda de um lado para o outro numa plataforma | Espantar com o jato ou voar por cima |
| Morcego | Voa em vaivém, sempre no mesmo trecho | Espantar com o jato ou esperar |
| Terreno que cede | Treme e cai 1 segundo depois de pisado; volta após 5 segundos | Passar rápido ou voar |
| Apagão | Só se vê a até 4 blocos do sargento; um relâmpago mostra tudo por 0,5 segundo, a cada 6 | Usar o relâmpago para planejar |

Depois de perder uma vida, o sargento pisca e fica protegido por 2 segundos.

## Missões

Cada missão apresenta uma novidade ou combina as anteriores. As de número ímpar são no morro, e as pares, na enchente.

| Nº | Missão | Tipo | Altura (blocos) | Pessoas | Bateria | Água (blocos/s) | Novidade |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | Escadaria | Morro | 40 | 1 | 90 | – | Voo e barreiras |
| 2 | Rua alagada | Enchente | 40 | 2 | 90 | 0,4 | Água subindo |
| 3 | Beco | Morro | 60 | 1 | 90 | – | Escorpiões e morcegos |
| 4 | Sobrado | Enchente | 60 | 2 | 100 | 0,5 | Fios soltos |
| 5 | Galeria | Morro | 60 | 2 | 90 | – | Apagão |
| 6 | Escola | Enchente | 60 | 3 | 95 | 0,6 | Resgates em lados opostos |
| 7 | Encosta | Morro | 80 | 2 | 95 | – | Terreno que cede |
| 8 | Hospital | Enchente | 80 | 3 | 100 | 0,7 | Fogo |
| 9 | Túnel | Morro | 80 | 2 | 90 | – | Apagão com fogo |
| 10 | Prédio | Enchente | 100 | 4 | 110 | 0,8 | Fios e fogo juntos |
| 11 | Pedreira | Morro | 100 | 3 | 95 | – | Tudo do morro |
| 12 | Barragem | Enchente | 120 | 5 | 120 | 0,9 | Tudo da enchente |

### Encerramento

O fim da missão 12 mostra o sargento de volta ao quartel, com os pontos e o recorde. Quem resgatou os 12 caramelos vê um final especial, com todos eles no quartel.

### Regras dos mapas

- Todo mapa tem 20 blocos de largura, a mesma da área visível. A câmera só se move na vertical.
- Cada mapa é um texto no código, com um caractere por bloco.
- Toda pessoa, todo caramelo e o fim da missão têm caminho possível, mesmo sem nenhuma carga.
- Cada mapa tem de 1 a 3 baterias extras.
- Nenhum perigo a menos de 4 blocos do começo da missão ou de um ponto de volta.

## Multiplayer

Na tela de título, escolhe-se 1, 2, 3 ou 4 jogadores. A partir de 2, a vez passa a cada vida perdida e a cada missão concluída, como no S@rnentos.

- **Progresso separado:** cada um tem suas vidas, pontos, missão, resgates, caramelos e cargas, e retoma de onde parou.
- **Quem perde a última vida:** sai da partida, e os outros continuam.
- **Quem termina a missão 12:** vê o encerramento e sai com a pontuação garantida.
- **Quem vence:** quem tem mais pontos. No empate, vale a missão mais alta e, depois, mais pessoas resgatadas. Se os três empatarem, dividem a posição.
- **Último em jogo:** continua sozinho até passar à frente de todos. Isso é conferido no fim de cada vez dele.
- **Controles:** cada um usa o seu Wiimote, ou todos passam o mesmo de mão em mão.
- **Identificação:** cada jogador tem uma cor de capacete.

## Telas e controles

A tela tem 640 x 480 pixels: 440 x 440 para o mapa, com blocos de 22 x 22, e uma faixa de 160 para o painel. Uma margem de 20 pixels em volta evita que a TV corte as bordas.

**Painel lateral:** bateria, cargas, vidas, pontos, recorde, missão, pessoas que faltam, caramelo e jogador da vez. Uma régua vertical mostra a altura do sargento e, na enchente, a da água.

| Tela | O que mostra | Para onde vai |
| --- | --- | --- |
| Título | S@rgento, recorde e escolha de 1 a 4 jogadores | Início de missão ou troca de jogador |
| Troca de jogador | Quem joga agora, com cor, vidas e pontos; espera o botão 2 | Início de missão ou jogo |
| Início de missão | Número, nome, tipo e pessoas a resgatar | Jogo |
| Jogo | Mapa e painel | Pausa, troca de jogador, fim de missão ou game over |
| Pausa | Continuar ou sair | Jogo ou título |
| Fim de missão | Resgates, bônus e pontos | Próxima missão, troca de jogador ou encerramento |
| Game over | Pontuação e opção de continuar | Missão atual ou título; no multiplayer, próximo jogador ou placar final |
| Encerramento | Volta ao quartel, total e caramelos | Título; no multiplayer, próximo jogador ou placar final |
| Placar final | Vencedor e classificação | Título |

**Controles, com o Wiimote deitado:**

| Botão | No jogo | Nos menus |
| --- | --- | --- |
| Esquerda e direita | Andar | Navegar |
| Para cima | Propulsor | Navegar |
| Para baixo | Descer mais rápido | Navegar |
| 2 | Jato d’água | Confirmar |
| 1 | Pôr uma carga no chão | Voltar |
| + | Pausar | Continuar |
| HOME | Sair do jogo | Sair do jogo |

## Som

A trilha é original, em funk carioca de 8 bits, só instrumental. Tudo é gerado no código, sem arquivos de áudio.

| Música | Onde toca | Como é |
| --- | --- | --- |
| Título | Tela de título | Começa como dobrado de banda dos bombeiros, e a batida de funk entra por cima |
| Tema do morro | Missões ímpares | Funk a 130 batidas por minuto, com grave marcado, melodia curta em tom menor e pausas para o suspense |
| Tema da enchente | Missões pares | A mesma melodia, que acelera de 130 até 150 batidas por minuto conforme a água se aproxima, com uma sirene ao fundo |
| Vinhetas | Missão concluída, vida perdida, game over e encerramento | De 2 a 5 segundos cada |

- **Efeitos:** propulsor, jato, carga armada, explosão, resgate, latido do caramelo, faísca, trovão, água próxima e bateria acabando.
- **Aviso de bateria:** aos 15 segundos e de novo nos últimos 5.
- **Volume:** os efeitos ficam acima da música. O propulsor e o jato são contínuos e baixos.
- **Pausa:** a música para e volta do mesmo ponto.

## Técnica

A base é o código do S@rnentos 1.1.0, que já resolveu os problemas do console. O jogo é em C, compilado na VPS e testado no Dolphin e no Wii.

**O que se copia do S@rnentos:** scripts de compilação, teste e envio pela rede, abertura do `main.c`, vídeo, fonte, Wiimotes, mistura de som, sequenciador, recorde, diário, vigia, jogadores e fluxo das telas.

**O que é novo:** física do sargento, água, perigos, cargas, vítimas, mapas verticais e apagão.

### Cuidados aprendidos no console

- Imagem Docker fixa, `devkitpro/devkitppc:20250527`, com GRRLIB 4.6.1.
- Não simplificar a abertura do `main.c`, incluindo a espera de 5 segundos.
- Manter as correções da área de texto da abertura e da fila do chip gráfico.
- Buffers de vídeo e som alinhados em 32 bytes e tirados do cache antes do uso.
- Uma voz só na `aesnd`, com a mistura feita no código.
- Conferir o cartão SD depois de copiar, ou enviar pela rede.

### Regras de projeto

- **Lógica separada:** regras, física, mapas e fluxo sem nada do Wii, para testar fora do console e facilitar uma versão web.
- **Física em passo fixo:** 60 passos por segundo, para o jogo se comportar igual em qualquer aparelho.
- **Desempenho:** 60 quadros por segundo no console, com chuva e apagão ligados.
- **Recorde:** `sd:/apps/sargento/recorde.txt`, gravado entre as missões ou ao sair. Sem cartão, o jogo funciona e só não salva.

## Etapas

Cada etapa termina com os testes passando e uma conferência no Wii de verdade. A seguinte só começa depois do aceite.

| Etapa | Entrega | Está pronta quando |
| --- | --- | --- |
| 1. Esqueleto | Base copiada e tela de título | Abre no Wii e sai com HOME |
| 2. Movimento | Missão 1 sem perigos, com voo, bateria e câmera | Voar é gostoso, e o sargento nunca atravessa parede |
| 3. Morro | Jato, cargas, barreiras, resgate, bichos e vidas | Dá para vencer e perder as missões 1 e 3 |
| 4. Enchente | Água, bote, helicóptero e fios | Dá para vencer e perder as missões 2 e 4 |
| 5. Jogo completo | 12 missões, multiplayer e todas as telas | Dá para ir da missão 1 ao encerramento, e 4 jogadores chegam ao placar |
| 6. Som | Temas, vinhetas e efeitos | A música acelera com a água, sem falhas no console |
| 7. Acabamento | Recorde, final especial e ajuste de dificuldade | O recorde continua lá depois de fechar e abrir o jogo |

A etapa 2 é a mais importante: se o voo não for bom, o resto não salva. Vale gastar tempo nela antes de seguir.

### Testes obrigatórios

- O sargento não atravessa parede em nenhuma velocidade.
- Um validador confere, em cada mapa, se tudo é alcançável sem usar cargas.
- Um piloto automático termina cada missão com folga de bateria e, na enchente, à frente da água.
- Carga não arma perto de vítima, e pessoa alcançada pela água sai de bote, sem pontos.
- Vida perdida volta ao último resgate, com a água 10 blocos abaixo.
- Pontos, vidas e caramelos de um jogador nunca aparecem no outro.
