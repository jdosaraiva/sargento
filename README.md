# S@rgento

O sargento S@raiva, do Corpo de Bombeiros, usa uma mochila voadora para resgatar moradores no morro e
na enchente. Homebrew para Nintendo Wii, de 1 a 4 jogadores revezando a vez, inspirado em H.E.R.O., com
personagem, mapas e gráficos próprios.

**Em construção: versão 0.3.0**, com as missões 1 e 3 das 12 previstas.

| Etapa | Situação |
| --- | --- |
| 1. Esqueleto | aprovada no Wii |
| 2. Movimento | aprovada no Wii |
| 3. Morro: jato, cargas, bichos, resgates e vidas | pronta, em teste no Wii |
| 4. Enchente: água, bote, helicóptero e fios | a fazer |
| 5. Jogo completo: 12 missões | a fazer |
| 6. Som próprio | a fazer; por enquanto, música e efeitos são os do S@rnentos |
| 7. Acabamento | a fazer |

As regras estão em [ESPECIFICACAO.md](ESPECIFICACAO.md), e o ponto em que o trabalho parou, em
[CONTINUIDADE.md](CONTINUIDADE.md). A base técnica vem do [S@rnentos](https://github.com/jdosaraiva/sarnentos)
e do [S@rpente](https://github.com/jdosaraiva/sarpente).

## Jogar

Desça o morro, abra caminho e encoste na vítima: ela sobe pelo cabo do helicóptero. A missão termina
no resgate da última pessoa.

| Botão (Wiimote deitado) | No jogo | Nos menus |
| --- | --- | --- |
| Esquerda e direita | andar | escolher |
| Para cima | voar | |
| Para baixo | descer mais rápido | |
| 2 | jato d'água | confirmar |
| 1 | pôr uma carga no chão | voltar |
| + | pausar | continuar |
| HOME | sair do jogo | sair do jogo |

- **Bateria:** gasta 1 unidade por segundo, ou 2 voando. Zerada, custa uma vida. Cada bateria extra dá 30.
- **Jato:** alcança 4 blocos, espanta bicho na hora e abre entulho em 4 segundos, que se somam.
- **Cargas:** são 5 por missão. Explodem em 2 segundos, abrem entulho e machucam a até 2 blocos. Não
  armam no ar nem perto de uma vítima.
- **Caramelo:** cada missão tem um cachorro fora do caminho, que vale 2.000 pontos. Só conta antes da
  última pessoa.
- **Vidas:** são 3. Ao perder uma, o sargento volta ao lugar do último resgate. Sozinho, dá para
  continuar da mesma missão depois do fim de jogo, com os pontos zerados.
- **2 a 4 jogadores:** a vez passa a cada vida perdida ou missão concluída, e vence quem fizer mais
  pontos. Cada um usa o Wiimote do seu número; se ele não estiver conectado, vale o primeiro, passado
  de mão em mão.

## Abrir no Wii

É preciso compilar antes: os binários não ficam no repositório.

### Pela rede, sem cartão

Com o Homebrew Channel aberto e o Wii na mesma rede do PC (o endereço aparece no menu HOME do canal):

```powershell
powershell -ExecutionPolicy Bypass -File enviar-wii.ps1 -Wii 192.168.1.50
```

O jogo vai para a memória do Wii e some ao sair. Com `-Instalar` no fim, o próprio Wii grava o jogo no
cartão: ele pergunta na TV antes e não apaga o recorde.

### Pelo cartão SD

1. Faça antes uma cópia do cartão inteiro no PC.
2. Copie `build/apps/sargento/` para dentro de `apps/` no cartão. Para atualizar, copie por cima, sem
   apagar a pasta: é nela que fica o recorde.
3. Ejete, coloque de novo e rode `conferir-cartao.ps1`, que compara a cópia com o original.

O jogo grava `recorde.txt` e `log.txt` (o diário da última vez que abriu) em `sd:/apps/sargento/`. Sem
cartão, ele funciona e só não grava.

## Compilar

```
bash compilar.sh
```

A compilação roda por SSH em uma VPS com Docker (`HOST`, no começo do script), em um container com 1 CPU,
1 GB e sem rede. O resultado vem para `build/`, com a pasta do Homebrew Channel em `build/apps/sargento/`.

**A imagem é fixa: `devkitpro/devkitppc:20250527`**, com a GRRLIB 4.6.1 compilada nela. Com uma imagem mais
nova, o S@rpente abria no Dolphin e quebrava no Wii. O README do S@rpente ensina a refazer a GRRLIB.

Os scripts usam a chave carregada no ssh-agent. Sem ela, param em vez de pedir a senha.

## Testar

```
bash testar.sh
```

Roda as regras com o gcc comum, na VPS, com sanitizadores de memória. Com um gcc no PC, também dá:
`make -C tests`. Cobre:

- **mapas:** tudo alcançável sem cargas, e nenhum bicho perto do começo ou de um ponto de volta;
- **voo:** velocidades exatas, vãos de 1 bloco, e o sargento nunca atravessa parede;
- **regras:** bateria, jato, cargas, bichos, resgates, vidas e pontos;
- **jogadores e telas:** nada de um passa para o outro, e tudo cabe na margem da TV;
- **dificuldade:** um piloto automático termina cada missão com folga, sem usar cargas;
- **som e recorde:** os mesmos testes do S@rnentos.

O AddressSanitizer às vezes trava na VPS antes de começar; `tests/rodar.sh` repete só nesse caso.

`tests/foto.c` desenha mapas e telas em uma imagem, sem o Wii. Como usar está no começo do arquivo.

### No Dolphin

1. Abra `build/sargento.dol`.
2. Em *Controllers*, deixe o Wii Remote 1 como *Emulated Wii Remote* e, em *Configure*, marque
   **Sideways Wii Remote**. Sem isso, as setas saem giradas.
3. Teclas padrão: setas, `2`, `1`, `E` (+) e `Enter` (HOME).

O Dolphin tolera erros que travam o console: o teste que vale é no Wii.

## Ajustar

| O que mudar | Onde |
| --- | --- |
| Voo, bateria, jato, cargas, bichos, pontos e cores | `source/config.h` |
| Mapas | `source/mapas_dados.c`; o `testar.sh` acusa mapa inválido |

Nos mapas: `.` ar, `#` terra, `T` tijolo, `D` concreto, `=` entulho, `S` começo, `P` pessoa,
`C` caramelo, `B` bateria extra, `E` escorpião, `M` morcego. Mudou uma regra? Atualize a especificação.

## Organização do código

| Arquivo em `source/` | O que faz | Usa o Wii? |
| --- | --- | --- |
| `config.h` | os números ajustáveis | não |
| `mapa`, `mapas_dados` | leitura dos mapas; as missões prontas | não |
| `sargento`, `camera` | física do voo, em 60 passos por segundo; o que aparece na tela | não |
| `missao` | uma missão de um jogador: bateria, jato, cargas, bichos, resgates | não |
| `partida`, `fluxo` | jogadores, vidas e vez; de uma tela para a outra | não |
| `telas`, `desenho` | o que cada tela mostra e o que cada botão faz | não |
| `musica`, `efeitos`, `mistura`, `fonte`, `recorde` | som e letras gerados no código; recorde | não |
| `tela`, `som`, `controle`, `diario`, `vigia` | vídeo, áudio, Wiimotes, `log.txt` e aviso de travamento | sim |
| `main.c` | abertura e laço principal | sim |

## Cuidados

- **Não simplifique a abertura do `main.c`**, incluindo a espera de 5 segundos: outras versões travaram
  no Wii.
- **Buffers de vídeo e de som:** alinhados em 32 bytes e tirados do cache antes do uso.
- **Uma voz só na `aesnd`:** `mistura.c` soma tudo. Com várias vozes, o som saía com buracos.
- **O recorde não é gravado no meio da missão**, porque o cartão demora.
- **Texto a pelo menos 20 px da borda**, porque as TVs cortam a imagem.

A história desses cuidados está no README do S@rnentos.
