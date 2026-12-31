#!/usr/bin/env bash
# Compila e roda os testes dentro do container (chamado por testar.sh).
#
# Com a aleatorização de endereços do kernel da VPS (mmap_rnd_bits=32), o
# sanitizador de endereços às vezes entra em laço antes do main, escrevendo só
# "AddressSanitizer:DEADLYSIGNAL" sem parar. Só nesse caso o teste é repetido.
# Falha de teste ou erro de memória de verdade (que traz relatório) reprova na hora.
set -uo pipefail

make -s clean && make -s testes || exit 1

for tentativa in $(seq 1 20); do
    # O head corta a saída: no laço, o programa morre em vez de encher o disco.
    saida=$(timeout -s KILL 60 ./testes 2>&1 | head -c 20000)
    codigo=$?
    if [ $codigo -ne 0 ] && [ -z "$(grep -v '^AddressSanit[A-Za-z:]*$' <<<"$saida" | grep -vE '^A[A-Za-z]*$')" ] \
       && [ "$(grep -c DEADLYSIGNAL <<<"$saida")" -gt 5 ]; then
        continue
    fi
    printf '%s\n' "$saida"
    [ "$tentativa" -gt 1 ] && echo "(o sanitizador não abriu em $((tentativa - 1)) tentativa(s); repetido)"
    exit $codigo
done
echo "O sanitizador não abriu em 20 tentativas"
exit 1
