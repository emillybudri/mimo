<p align="center"><img src="docs/icone.png" width="96" alt=""></p>

<h1 align="center">Mimo</h1>

<p align="center">Widgets bonitos e leves para a área de trabalho do Windows.<br>
Um arquivo só, 400 KB, sem instalação e sem nada rodando por trás.</p>

<p align="center"><img src="docs/capturas/vitrine.png" alt="Relógio, calendário, tarefas, relógio de ponteiros, rede, sistema, nota, contagem regressiva, frases e atalhos sobre um fundo rosa e lilás"></p>

[English below](#english)

## O que tem

| Widget | Para que serve |
|---|---|
| **Relógio** | Hora grande, empilhada ou em linha, com data, segundos e formato 12 h opcionais |
| **Relógio de ponteiros** | Mostrador analógico, com ponteiro de segundos e números opcionais |
| **Calendário** | Mês com o dia de hoje marcado; setas para navegar, clique no título para voltar a hoje |
| **Tarefas** | Lista de afazeres: clique no círculo para concluir, no texto para editar, arraste para reordenar |
| **Nota** | Um bilhete na tela, com título e texto livre |
| **Sistema** | Uso de CPU, memória, disco e bateria em barras |
| **Rede** | Velocidade de download e upload com gráfico do último minuto |
| **Contagem regressiva** | Quantos dias faltam para uma data (ou quantos se passaram) |
| **Frases** | Uma frase por dia, por intervalo ou a cada clique, tirada de um arquivo seu |
| **Atalhos** | Programas, pastas, arquivos e sites com o ícone de verdade; arraste para dentro |
| **Foto** | Uma moldura para a foto que você escolher ou arrastar até ela |

Cada widget pode ter tema, tamanho e transparência próprios, tudo pelo botão direito.

<p align="center"><img src="docs/capturas/temas.png" alt="O mesmo relógio nos nove temas: rosa, papel, menta, lavanda, noite, grafite, oceano, vidro e transparente"></p>

## Como usar

1. Baixe o `mimo.exe` na página de [versões](https://github.com/emillybudri/mimo/releases).
2. Abra. Aparecem um relógio, um calendário e uma lista de tarefas no canto da tela, e um ícone na bandeja (perto do relógio do Windows).
3. Clique com o **botão direito** num widget para mudar tema, tamanho, transparência e as opções dele. O ícone da bandeja adiciona widgets novos, troca o tema de todos e liga o **Iniciar com o Windows**.
4. Para arrastar os widgets pela tela, marque **Mover widgets**; desmarque quando terminar.

Os widgets ficam no fundo, atrás das janelas, como parte do papel de parede. Não aparecem na barra de tarefas nem no Alt+Tab.

### Onde ficam os dados

Tudo mora em `%APPDATA%\Mimo`: o `mimo.ini` com as posições e opções, e um arquivo de texto para cada lista de tarefas, nota e lista de frases. São arquivos simples, que você pode abrir, copiar e guardar.

**Modo portátil:** ponha um `mimo.ini` (pode ser vazio) ao lado do `mimo.exe` e os dados passam a ficar nessa pasta. Bom para pendrive ou para guardar tudo junto numa pasta sincronizada.

### Personalizar

O `mimo.ini` é editado pelo próprio app, mas também pode ser editado à mão (**Editar configuração** no menu): o Mimo percebe quando você salva e recarrega sozinho. Dá para criar temas com as suas cores, trocar a fonte, mudar o tamanho e a largura de cada widget e muito mais. Todas as opções estão em [docs/CONFIGURACAO.md](docs/CONFIGURACAO.md), e há um exemplo completo em [exemplos/vitrine.ini](exemplos/vitrine.ini).

Fontes próprias: ponha arquivos `.ttf` ou `.otf` numa pasta `fontes` ao lado do programa ou da configuração e use o nome da fonte em `Fonte=`.

## Leve de verdade

Medido com `tools\medir.ps1`, durante 5 minutos, com relógio, calendário, tarefas e sistema abertos, num notebook com Intel Core i5-13420H e Windows 11:

| Medida | Resultado |
|---|---|
| Tamanho do `mimo.exe` | 401 KB |
| Tempo até abrir | 441 ms |
| Memória em uso (média) | 10,6 MB |
| Memória privada | 8,4 MB |
| CPU por hora | 9,4 s |
| CPU média | 0,022 % |
| Threads | 8 |
| Objetos GDI | 25 |

Por que gasta tão pouco:

- **Só redesenha quando algo muda.** O relógio acorda uma vez por minuto, alinhado à virada do minuto; o calendário, uma vez por dia, à meia-noite. Não há laço rodando sem parar.
- **Para quando a tela apaga.** Com o monitor desligado, nenhum widget atualiza.
- **Modo econômico do Windows** (EcoQoS): o processo pede para rodar nos núcleos de baixo consumo.
- **Desenho em software direto na janela**, sem placa de vídeo, sem navegador embutido e sem linguagem de script.
- **Um processo só, sem serviço, sem atualizador e sem acesso à internet.**

Para medir no seu computador: `powershell -File tools\medir.ps1 -Minutos 5`.

## Compilar

Precisa só do [Zig](https://ziglang.org/download/) 0.17 (`winget install zig.zig`), que já traz o compilador de C++ e as bibliotecas do Windows.

```
.\build.cmd
```

Ou, no Git Bash ou no WSL, `sh build.sh`. O programa sai em `dist\mimo.exe`.

Para ver os widgets sem abrir o app (útil para testar temas):

```
dist\mimo.exe --dados exemplos\pasta --png capturas --esperar 3
```

`--dados` usa outra pasta de dados, `--png` salva cada widget como imagem e fecha, `--esperar` dá alguns segundos para os medidores coletarem amostras.

### Organização do código

```
src/
  main.cpp       janelas, menus, bandeja, posições e recarga da configuração
  app.h          tipos comuns: Widget, Canvas, Theme, Ini
  canvas.cpp     desenho com Direct2D e DirectWrite, fontes próprias
  theme.cpp      temas prontos e personalizados
  editor.cpp     caixa de texto para editar no lugar, área de transferência, escolher arquivo
  util.cpp       texto, datas, arquivos e o leitor de .ini que preserva comentários
  widgets/       um arquivo por widget
res/             ícone e informações de versão
tools/           medição, vitrine e geração do ícone
```

Um widget novo é uma classe que herda de `Widget`, implementa `Size()` e `Draw()` e entra na lista de `widgets.cpp`.

## Licença

[MIT](LICENSE). Use, modifique e distribua à vontade.

---

## English

**Mimo** is a set of small, pretty widgets for the Windows desktop: clock, analog clock, calendar, tasks, note, system monitor, network monitor, countdown, quotes, shortcuts and a photo frame. It is a single 400 KB executable with no installer and no dependencies, and the interface follows your Windows language (Portuguese or English).

- Right-click any widget to change its theme, size, opacity and options. Use the tray icon to add widgets, change the theme of all of them and turn on **Start with Windows**.
- Turn on **Move widgets** to drag them around.
- Settings live in `%APPDATA%\Mimo\mimo.ini` and reload automatically when you save the file. Put a `mimo.ini` next to `mimo.exe` for portable mode.
- Every option is listed in [docs/CONFIGURACAO.md](docs/CONFIGURACAO.md) (in Portuguese; option names are the same in both languages, and `Idioma=en` forces English).

Measured over 5 minutes with four widgets open (Core i5-13420H, Windows 11): **10.6 MB** of memory, **9.4 s of CPU per hour** (0.022 % on average), 441 ms to start. Widgets only wake up when their content changes and stop updating while the screen is off.

Build with [Zig](https://ziglang.org/download/) 0.17: run `.\build.cmd`, and the program is written to `dist\mimo.exe`.

MIT licensed.
