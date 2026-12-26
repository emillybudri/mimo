<p align="right"><a href="./CONFIGURATION.md">English</a> · <strong>Português</strong></p>

# Configuração

Quase tudo se ajusta pelo botão direito num widget ou no ícone da bandeja. Este guia é para quem quer ir além, editando o `mimo.ini` à mão (**Editar configuração** no menu). Ao salvar o arquivo, o Mimo recarrega sozinho.

O arquivo fica em `%APPDATA%\Mimo\mimo.ini`, ou ao lado do `mimo.exe` no modo portátil (no Mac, `~/Library/Application Support/Mimo/mimo.ini` ou ao lado do `Mimo.app`). É um `.ini` comum em UTF-8: seções entre colchetes, uma opção por linha, `;` ou `#` no começo da linha para comentários (que o Mimo preserva ao salvar).

Valores de sim e não aceitam `1`, `sim`, `true`, `yes` ou `on` para ligar, e qualquer outra coisa para desligar.

## Geral

```ini
[Geral]
Tema=rosa
Idioma=auto
Travado=1
Bandeja=1
Fonte=Segoe UI
```

| Opção | O que faz | Padrão |
|---|---|---|
| `Tema` | Tema de todos os widgets que não escolheram o seu | `rosa` |
| `Idioma` | `auto` (o do sistema), `pt` ou `en` | `auto` |
| `Travado` | `0` deixa arrastar os widgets pela tela | `1` |
| `Bandeja` | `0` esconde o ícone da bandeja | `1` |
| `Fonte` | Fonte de todos os widgets | `Segoe UI` (a do sistema no Mac) |

## Widgets

Cada widget é uma seção. O nome da seção é livre (é por ele que o Mimo guarda os arquivos de texto do widget) e o tipo vem em `Tipo`:

```ini
[cozinha]
Tipo=tarefas
Titulo=Mercado
Tema=menta
X=1500
Y=80
```

Opções que todo widget aceita:

| Opção | O que faz | Padrão |
|---|---|---|
| `Tipo` | O tipo do widget (tabela abaixo) | obrigatório |
| `X`, `Y` | Posição na tela, em pixels (pontos no Mac), a partir do canto superior esquerdo | ao lado dos outros |
| `Tema` | Tema só deste widget | o de `[Geral]` |
| `Escala` | Tamanho em porcentagem, de 40 a 400 | `100` |
| `Opacidade` | Transparência em porcentagem, de 10 a 100 | `100` |
| `Fundo`, `Superficie`, `Texto`, `Suave`, `Destaque` | Troca uma cor do tema só neste widget | do tema |
| `Raio` | Arredondamento dos cantos, em pixels | do tema |
| `Fonte` | Fonte só deste widget | a geral |
| `Sombra` | Sombra atrás do texto, boa sobre fundos sem painel | do tema |
| `Fosco` | No Mac, desfoca o papel de parede atrás do painel; aparece melhor com um `Fundo` translúcido | ligado no `vidro`, desligado nos outros |

| `Tipo` | Também aceita | Widget |
|---|---|---|
| `relogio` | `clock` | Relógio |
| `analogico` | `analog` | Relógio de ponteiros |
| `calendario` | `calendar` | Calendário |
| `tarefas` | `tasks` | Tarefas |
| `nota` | `note` | Nota |
| `sistema` | `system` | Sistema |
| `rede` | `network` | Rede |
| `contagem` | `countdown` | Contagem regressiva |
| `frases` | `quotes` | Frases |
| `atalhos` | `launcher` | Atalhos |
| `foto` | `picture` | Foto |

### Relógio

| Opção | O que faz | Padrão |
|---|---|---|
| `Estilo` | `empilhado` (horas em cima, minutos embaixo) ou `linha` | `empilhado` |
| `Formato` | `24` ou `12` | `24` |
| `Segundos` | Mostra os segundos (acorda uma vez por segundo) | `0` |
| `Data` | Mostra a data embaixo | `1` |

### Relógio de ponteiros

| Opção | O que faz | Padrão |
|---|---|---|
| `Segundos` | Ponteiro de segundos | `0` |
| `Numeros` | Números das horas no mostrador | `0` |

### Calendário

Não tem opções. O primeiro dia da semana e os nomes dos meses seguem o sistema.

### Tarefas

| Opção | O que faz | Padrão |
|---|---|---|
| `Titulo` | Nome da lista | `Tarefas` |
| `Largura` | Largura em pixels, de 220 a 900 | `340` |

As tarefas ficam em `<seção>.tarefas.txt`, uma por linha: `0` ou `1` (feita), um TAB e o texto.

No widget: clique no **+** para adicionar, no círculo para concluir, no texto para editar e no **×** para apagar. Arraste uma tarefa para mudar a ordem. Enquanto edita, **Enter** salva, **Tab** passa para a próxima e **Esc** cancela.

### Nota

| Opção | O que faz | Padrão |
|---|---|---|
| `Titulo` | Título da nota | `Nota` |
| `Largura` | Largura em pixels, de 200 a 900 | `300` |
| `Altura` | Altura mínima; a nota cresce com o texto | `150` |

O texto fica em `<seção>.nota.txt`. Ao editar, **Ctrl+Enter** (ou **⌘Enter** no Mac) salva e **Esc** cancela.

### Sistema

| Opção | O que faz | Padrão |
|---|---|---|
| `Itens` | Quais barras mostrar, separadas por vírgula: `cpu`, `memoria` (ou `memory`, `ram`), `disco` (ou `disk`), `bateria` (ou `battery`) | todas |
| `Disco` | Qual unidade medir; no Mac, uma pasta como `/Volumes/Backup` | `C:` (`/` no Mac) |
| `Intervalo` | Segundos entre as leituras, de 1 a 60 | `2` |

A bateria só aparece em computadores que têm uma.

### Rede

| Opção | O que faz | Padrão |
|---|---|---|
| `Intervalo` | Segundos entre as leituras, de 1 a 60 | `1` |

Soma todas as placas de rede ligadas.

### Contagem regressiva

| Opção | O que faz | Padrão |
|---|---|---|
| `Titulo` | O nome do evento | `Férias` |
| `Data` | `2027-01-15` ou `15/01/2027` | nenhuma |
| `Hora` | `18:30`, para contar horas e minutos no último dia | nenhuma |

Clique no título ou na data para mudar.

### Frases

| Opção | O que faz | Padrão |
|---|---|---|
| `Intervalo` | `0` troca uma vez por dia; um número troca a cada tantos minutos; `-1` só troca ao clicar | `0` |
| `Largura` | Largura em pixels, de 200 a 900 | `340` |

As frases ficam em `<seção>.frases.txt`, uma por linha. Para mostrar o autor, termine a linha com ` — Nome`. Linhas começando com `#` são ignoradas. Clique no widget para ver a próxima.

### Atalhos

| Opção | O que faz | Padrão |
|---|---|---|
| `Colunas` | Quantos atalhos por linha, de 1 a 8 | `4` |
| `Atalho1` a `Atalho24` | `Nome|destino`: um programa, pasta, arquivo ou endereço da web | nenhum |

```ini
[trabalho]
Tipo=atalhos
Atalho1=Planilha|C:\Users\Eu\Documents\contas.xlsx
Atalho2=Downloads|C:\Users\Eu\Downloads
Atalho3=Agenda|https://calendar.google.com
```

No Mac, os destinos são como `/Applications/Safari.app` ou `~/Downloads`.

Também dá para arrastar arquivos e pastas até o widget, ou usar o botão direito.

### Foto

| Opção | O que faz | Padrão |
|---|---|---|
| `Imagem` | Caminho da foto (JPG, PNG, BMP, GIF, WebP, HEIC ou TIFF) | nenhuma |
| `Largura` | Largura em pixels | `260` |
| `Altura` | Altura em pixels; `0` segue a proporção da foto | `0` |
| `Ajuste` | `preencher` corta para encher a moldura; `conter` mostra a foto inteira | `preencher` |

Arraste uma imagem até a moldura para trocar.

## Temas

Os temas prontos são `rosa`, `papel`, `menta`, `lavanda`, `noite`, `grafite`, `oceano`, `vidro` e `transparente`.

Para criar o seu, faça uma seção `[tema:nome]` partindo de um deles e troque só o que quiser:

```ini
[tema:pessego]
Base=papel
Fundo=#FFE8D6F0
Superficie=#FFF6EE
Texto=#5B3A29
Suave=#A07D68
Destaque=#E07A3F
Raio=18
Fonte=Georgia

[Geral]
Tema=pessego
```

O tema novo aparece nos menus junto com os prontos.

| Cor | Onde aparece |
|---|---|
| `Fundo` | O painel do widget |
| `Superficie` | Áreas de dentro: campos, trilhas das barras, linhas |
| `Texto` | O texto principal |
| `Suave` | Texto de apoio, datas, legendas |
| `Destaque` | Minutos do relógio, o dia de hoje, botões, barras |

Cores aceitam `#RGB`, `#RRGGBB`, `#RRGGBBAA` (os dois últimos dígitos são a transparência) ou `r,g,b` e `r,g,b,a` de 0 a 255.

## Fontes

O Mimo usa qualquer fonte instalada no sistema. Para usar uma fonte sem instalar, ponha os arquivos `.ttf` ou `.otf` numa pasta `fontes` ao lado do `mimo.exe` (ou do `Mimo.app`) ou do `mimo.ini` e escreva o nome da família em `Fonte=`.

## Linha de comando

| Opção | O que faz |
|---|---|
| `--dados <pasta>` | Usa outra pasta de dados (dá para ter vários conjuntos de widgets) |
| `--png <pasta>` | Salva cada widget como imagem PNG e fecha, sem mostrar nada |
| `--esperar <segundos>` | Com `--png`, espera antes de salvar para os medidores coletarem amostras |

`--data` e `--wait` também funcionam. No Mac, o programa é `Mimo.app/Contents/MacOS/mimo`.
