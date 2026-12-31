# Testes com o gcc comum do sistema (nada do Wii).
#   make -C tests
CC      ?= gcc
CFLAGS  := -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -I../source -I.
LDLIBS  := -lm

MODULOS := telas desenho camera mapa mapas_dados sargento missao partida fluxo fonte efeitos musica recorde mistura
FONTES  := testes.c falsos.c validador.c piloto.c $(MODULOS:%=../source/%.c)

.PHONY: testar clean
testar: testes
	./testes

testes: $(FONTES) $(wildcard *.h ../source/*.h)
	$(CC) $(CFLAGS) -o $@ $(FONTES) $(LDLIBS)

clean:
	rm -f testes
