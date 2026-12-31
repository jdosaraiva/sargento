"""Gera hbc/icon.png (128 x 48, o tamanho do Homebrew Channel) com a fonte do jogo.

Lê os glifos direto de source/fonte.c, para o ícone usar as mesmas letras da tela.
Só usa a biblioteca padrão do Python.

Uso:  python hbc/gerar_icone.py
"""
import re
import struct
import zlib
from pathlib import Path

AQUI = Path(__file__).resolve().parent
FONTE_C = AQUI.parent / "source" / "fonte.c"
SAIDA = AQUI / "icon.png"

L, A = 128, 48
FUNDO = (0x10, 0x18, 0x20)
CAMPO = (0x18, 0x24, 0x30)
PAREDE = (0x60, 0x70, 0x80)
AMARELO = (0xFF, 0xC8, 0x30)
LETRA = {
    "V": (0x40, 0xC0, 0x40),   # capacete do jogador 1
    "P": (0xE8, 0xC0, 0x98),   # rosto
    "U": (0xC8, 0x90, 0x30),   # uniforme
    "F": (0xF0, 0xF0, 0x60),   # faixa refletiva
    "M": (0x90, 0xA0, 0xB0),   # mochila
    "J": (0xFF, 0x8C, 0x1A),   # chama do propulsor
    "A": (0x50, 0xA0, 0xF0),   # agua
    "C": (0xB0, 0x78, 0x40),   # cachorro caramelo
    "O": (0x10, 0x10, 0x10),   # olho e focinho
}
SARGENTO = [
    "...VVVV.....",
    "..VVVVVV....",
    "...PPPO.....",
    "MM.PPPP.....",
    "MMUUUUUUU.AA",
    "MMFFFFF.....",
    "MMUUUUU.....",
    "JJ.UU.UU....",
    "J..UU..U....",
]
CARAMELO = [
    "..CC........",
    ".CCCC......C",
    "OCCOC......C",
    ".CCCCCCCCCC.",
    "...CCCCCCCC.",
    "...CCCCCCCC.",
    "...C.C..C.C.",
    "...C.C..C.C.",
]


def ler_glifos():
    """Mapeia cada caractere ASCII da tabela de fonte.c para suas 8 linhas."""
    texto = FONTE_C.read_text(encoding="utf-8")
    glifos = {}
    for m in re.finditer(r'/\* (.) \*/ G\(((?:"[.#]{5}",?){8})\)', texto):
        linhas = re.findall(r'"([.#]{5})"', m.group(2))
        glifos[m.group(1)] = linhas
    return glifos


def main():
    img = [[FUNDO for _ in range(L)] for _ in range(A)]

    def ret(x, y, w, h, cor):
        for yy in range(max(0, y), min(A, y + h)):
            for xx in range(max(0, x), min(L, x + w)):
                img[yy][xx] = cor

    # Moldura
    ret(0, 0, L, 2, PAREDE); ret(0, A - 2, L, 2, PAREDE)
    ret(0, 0, 2, A, PAREDE); ret(L - 2, 0, 2, A, PAREDE)
    ret(2, 2, L - 4, A - 4, CAMPO)

    # Título com a fonte do jogo, escala 2 (células de 6 x 10 pontos)
    glifos = ler_glifos()
    titulo = "S@rgento"
    escala = 2
    largura = len(titulo) * 6 * escala
    x0 = (L - largura) // 2 + escala // 2
    y0 = 4
    for i, ch in enumerate(titulo):
        for ly, linha in enumerate(glifos[ch]):
            for lx, c in enumerate(linha):
                if c == "#":
                    ret(x0 + (i * 6 + lx) * escala, y0 + ly * escala, escala, escala, AMARELO)

    # O sargento joga água, e o caramelo espera; 2 pontos por quadradinho
    def desenho(x, y, linhas):
        for ly, linha in enumerate(linhas):
            for lx, c in enumerate(linha):
                if c != ".":
                    ret(x + lx * 2, y + ly * 2, 2, 2, LETRA[c])

    desenho(24, 25, SARGENTO)
    ret(48, 33, 18, 2, LETRA["A"])
    desenho(78, 27, CARAMELO)

    # PNG RGB de 8 bits, sem bibliotecas externas
    cru = b"".join(b"\x00" + bytes(c for px in linha for c in px) for linha in img)

    def pedaco(tipo, dados):
        bloco = tipo + dados
        return struct.pack(">I", len(dados)) + bloco + struct.pack(">I", zlib.crc32(bloco) & 0xFFFFFFFF)

    png = (b"\x89PNG\r\n\x1a\n"
           + pedaco(b"IHDR", struct.pack(">IIBBBBB", L, A, 8, 2, 0, 0, 0))
           + pedaco(b"IDAT", zlib.compress(cru, 9))
           + pedaco(b"IEND", b""))
    SAIDA.write_bytes(png)
    print(f"{SAIDA} ({L}x{A}, {len(png)} bytes, {len(glifos)} glifos lidos)")


if __name__ == "__main__":
    main()
