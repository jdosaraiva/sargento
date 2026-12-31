# Continuidade do S@rgento

Situação em 31/12/2026, no fim do dia. Para retomar: "Leia sargento/CONTINUIDADE.md e continue".

Leia também `prompts/sargento-bootstrap.md` (regras do trabalho; fica na pasta de cima, fora do repositório) e `ESPECIFICACAO.md` (o jogo).

## Onde parou

| Etapa | Versão | Situação |
| --- | --- | --- |
| 1. Esqueleto | 0.1.0 | Aprovada no Wii |
| 2. Movimento | 0.2.0 | Aprovada no Wii, com o voo Equilibrado |
| 3. Morro | 0.3.0 | Enviada à memória do Wii; **falta o retorno do teste e o ok** |
| 4. Enchente | – | Próxima, só depois do ok da etapa 3 |
| 5 a 7 | – | Jogo completo, som, acabamento |

- Nada foi instalado no cartão SD: a 0.3.0 só foi para a memória, e some ao sair do jogo.
- Código no GitHub, público: https://github.com/jdosaraiva/sargento, branch `main`. A 0.3.0 é o primeiro commit (31/12/2026).
- Commit e push só com pedido. O nome e o e-mail do autor estão configurados neste repositório; num clone novo, conferir antes do primeiro commit.
- Como o repositório é público, não pôr nele senhas, chaves nem o endereço do Wii.
- O `README.md` já existe; atualizar a tabela de etapas a cada versão e revisar tudo na etapa 7.
- `sarnentos/` e `sarpente/` não foram alterados.

## Primeiro passo ao retomar

Perguntar como foi a 0.3.0 no Wii:

1. Deu para vencer e perder as missões 1 e 3, e continuar depois das três vidas?
2. Os bichos estão fáceis, justos ou irritantes? Dá para vê-los bem na TV?
3. Os 4 segundos de jato no entulho cansam? As cargas valem a pena?
4. Algo travou ou engasgou, com o jato e a explosão?

## O que a 0.3.0 tem

- Missões 1 (Escadaria) e 3 (Beco); depois do Beco vem um encerramento simples.
- Jato, cargas, barreiras, escorpião, morcego, resgates, caramelo, 3 vidas, continuar.
- Revezamento de 2 a 4 jogadores e placar: passam nos testes, ainda não foram conferidos no Wii.
- Provisórios: efeitos e música do título são do S@rnentos (trocar na etapa 6); no jogo não há música.

## Conferido no PC

- `testar.sh`: 32.534 verificações, 0 falhas.
- Piloto automático, 20 partidas por caso, sem usar cargas: venceu todas.

| Caso | Sem perder vida | Bateria que sobrou, no pior caso |
| --- | --- | --- |
| Missão 1 | 20 de 20 | 95 |
| Missão 1 com o caramelo | 20 de 20 | 84 |
| Missão 3 | 18 de 20 | 81 |
| Missão 3 com o caramelo | 19 de 20 | 49 |

A bateria de sobra vale só para as partidas sem vida perdida, e conta as baterias extras que ele pega.

- No Dolphin, só foi conferido que o jogo abre até o título. As cenas foram conferidas em imagens de `tests/foto.c`.

## Decisões já aceitas (não estão na especificação)

- Toda barreira é alcançável pelo lado, porque o jato só sai para os lados.
- Ao continuar, ficam os caramelos das missões já concluídas.
- Caramelo levado pelo bote não conta para o final especial.
- Depois de perder uma vida, não voltam as baterias extras usadas, o fogo apagado nem os bichos espantados.
- Os 4 s de jato na barreira se acumulam.
- A carga só arma com o sargento no chão, e a explosão atravessa paredes.
- "Para baixo" só acelera a queda, até 8 blocos/s.
- A água nunca sobe ao recuar.

## Etapa 4: o que fazer

- Água subindo a partir de 5 s, com 3 s de fôlego; bote que busca a vítima alcançada, sem pontos; helicóptero no topo; fios soltos (2 s ligados, 1,5 s desligados, com faísca antes).
- Vida perdida: água 10 blocos abaixo do ponto de volta, sem nunca subir por causa disso.
- Mapas das missões 2 (Rua alagada, 40 blocos) e 4 (Sobrado, 60 blocos).
- Régua do painel com a altura da água; validador e piloto para a enchente.
- Pronta quando der para vencer e perder as missões 2 e 4.
- Conta a lembrar: sem baterias extras, a bateria acaba antes de a água chegar ao topo nas 6 enchentes (missão 12: 120 s contra 138 s). Não impede nada.

## Onde está cada coisa

| Arquivo | O que é |
| --- | --- |
| `ESPECIFICACAO.md` | O jogo: regras, missões, telas e etapas |
| `source/config.h` | Todos os números ajustáveis |
| `source/mapas_dados.c` | Os mapas, em texto |
| `source/missao.c` | Regras: bateria, jato, cargas, bichos, resgates |
| `source/sargento.c` | Física do voo |
| `source/partida.c`, `fluxo.c` | Jogadores, vidas, revezamento, ordem das telas |
| `source/telas.c`, `desenho.c` | Telas e desenho do jogo |
| `source/main.c` | Abertura do Wii (não mudar a ordem) e laço principal |
| `tests/validador.c`, `piloto.c`, `foto.c` | Confere mapas, joga sozinho, fotografa as telas |

## Comandos

No Git Bash, com a chave SSH carregada:

- Testar: `bash C:/Dev/vps-workspace/sargento/testar.sh`
- Compilar: `bash C:/Dev/vps-workspace/sargento/compilar.sh`

No PowerShell, com o Homebrew Channel aberto e um ok a cada envio:

- Enviar à memória: `powershell -ExecutionPolicy Bypass -File C:\Dev\vps-workspace\sargento\enviar-wii.ps1 -Wii 192.168.1.50` (trocar pelo endereço que aparece no menu HOME do Homebrew Channel)

O sanitizador às vezes não abre na VPS; o `rodar.sh` repete sozinho, e isso é normal. O `foto.c` precisa da imagem dos testes (`devkitpro/devkitppc:latest`), que tem `gcc`; o jogo é compilado com a imagem fixa `20250527`.
