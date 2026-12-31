#!/usr/bin/env bash
# Compila o S@rgento na VPS e traz o .dol e o .elf para sargento/build/.
#
# Uso (Git Bash ou PowerShell):  bash sargento/compilar.sh
#
# Usa o ssh/scp do OpenSSH do Windows, que lê a chave do ssh-agent do Windows.
# O container roda só durante a compilação: sem rede, sem portas, 1 CPU e 1 GB.
set -euo pipefail

HOST=devsaraiva
REMOTO=/docker/jogo-wii/sargento
# Imagem fixa de maio/2025 (gcc 15.1, libogc 2.11.0). A de nov/2026 (gcc 16,
# libogc 3.2.1) gerava um jogo que funcionava no Dolphin mas quebrava no Wii.
IMAGEM=devkitpro/devkitppc:20250527
GRRLIB=/docker/jogo-wii/grrlib/instalado-2025  # GRRLIB v4.6.1 compilada com essa imagem (ver sarpente/README.md)

AQUI="$(cd "$(dirname "$0")" && pwd)"

if [ -x /c/Windows/System32/OpenSSH/ssh.exe ]; then
    SSH=/c/Windows/System32/OpenSSH/ssh.exe
    SCP=/c/Windows/System32/OpenSSH/scp.exe
else
    SSH=ssh
    SCP=scp
fi
SSH_OPC=(-o BatchMode=yes -o ConnectTimeout=15)

echo "==> Enviando o código para $HOST:$REMOTO"
tar -C "$AQUI" -cf - Makefile source \
  | "$SSH" "${SSH_OPC[@]}" "$HOST" \
      "mkdir -p '$REMOTO' && cd '$REMOTO' && rm -rf source Makefile && tar -xf -"

echo "==> Compilando (docker run --rm --cpus 1 --memory 1g --network none)"
"$SSH" "${SSH_OPC[@]}" "$HOST" \
  "test -f '$GRRLIB/lib/libgrrlib.a' || { echo 'GRRLIB não encontrada em $GRRLIB (ver sarpente/README.md)'; exit 1; }; \
   cd '$REMOTO' && docker run --rm --cpus 1 --memory 1g --network none \
     -v '$REMOTO':/projeto -v '$GRRLIB':/grrlib:ro -w /projeto $IMAGEM make"

echo "==> Trazendo os binários para $AQUI/build/"
mkdir -p "$AQUI/build"
"$SCP" "${SSH_OPC[@]}" -q "$HOST:$REMOTO/sargento.dol" "$HOST:$REMOTO/sargento.elf" "$(cygpath -w "$AQUI/build" 2>/dev/null || echo "$AQUI/build")"

echo "==> Montando a pasta do Homebrew Channel em build/apps/sargento/"
APP="$AQUI/build/apps/sargento"
mkdir -p "$APP"
cp "$AQUI/build/sargento.dol" "$APP/boot.dol"
cp "$AQUI/hbc/meta.xml" "$AQUI/hbc/icon.png" "$APP/"

ls -l "$AQUI/build" "$APP"
echo "==> Pronto: build/sargento.dol e build/apps/sargento/ (copie a pasta sargento para apps/ no cartão)"
