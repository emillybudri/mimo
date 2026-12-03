# Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
import glob
import os
import sys

from PIL import Image, ImageDraw, ImageFilter

origem, destino = sys.argv[1], sys.argv[2]
ordem = ["relogio", "calendario", "tarefas", "analogico", "sistema", "rede", "nota", "contagem", "frases", "atalhos"]
arquivos = sorted(glob.glob(os.path.join(origem, "*.png")),
                  key=lambda f: ordem.index(os.path.basename(f)[:-4]) if os.path.basename(f)[:-4] in ordem else 99)
imagens = [Image.open(f).convert("RGBA") for f in arquivos]

colunas, margem = 4, 40
largura_coluna = max(i.width for i in imagens)
alturas = [margem] * colunas
posicoes = []
for img in imagens:
    c = alturas.index(min(alturas))
    posicoes.append((margem + c * (largura_coluna + margem) + (largura_coluna - img.width) // 2, alturas[c]))
    alturas[c] += img.height + margem

W, H = margem + colunas * (largura_coluna + margem), max(alturas)
fundo = Image.new("RGB", (W, H))
d = ImageDraw.Draw(fundo)
topo, base = (247, 200, 215), (126, 140, 200)
for y in range(H):
    t = y / H
    d.line([(0, y), (W, y)], fill=tuple(round(a + (b - a) * t) for a, b in zip(topo, base)))
fundo = fundo.convert("RGBA")

sombra = Image.new("RGBA", (W, H), (0, 0, 0, 0))
for img, (x, y) in zip(imagens, posicoes):
    alpha = img.split()[3].point(lambda a: 70 if a > 0 else 0)
    sombra.paste((40, 20, 60, 255), (x, y + 8), alpha)
fundo.alpha_composite(sombra.filter(ImageFilter.GaussianBlur(14)))
for img, pos in zip(imagens, posicoes):
    fundo.alpha_composite(img, pos)
fundo.convert("RGB").save(destino, optimize=True)
