<p align="right"><a href="./README.md">English</a> · <strong>Português</strong></p>

<p align="center"><img src="docs/icone.png" width="96" alt=""></p>

<h1 align="center">Mimo</h1>

<p align="center">Widgets bonitos e leves para a área de trabalho do Windows e do macOS.<br>
Um arquivo pequeno, sem instalação e sem nada rodando por trás.</p>

<p align="center">
  <a href="https://github.com/emillybudri/mimo/releases/latest"><img alt="Última versão" src="https://img.shields.io/github/v/release/emillybudri/mimo?color=e0607e&label=vers%C3%A3o" /></a>
  <a href="https://github.com/emillybudri/mimo/actions/workflows/build.yml"><img alt="Build" src="https://github.com/emillybudri/mimo/actions/workflows/build.yml/badge.svg" /></a>
  <a href="./LICENSE"><img alt="Licença MIT" src="https://img.shields.io/badge/licen%C3%A7a-MIT-8b5cf6" /></a>
  <img alt="Windows 10 e 11, 64 bits" src="https://img.shields.io/badge/Windows-10%20%C2%B7%2011-0ea5e9" />
  <img alt="macOS 13 ou mais recente" src="https://img.shields.io/badge/macOS-13%2B-64748b" />
</p>

<p align="center">
  <a href="#o-que-tem">Widgets</a> ·
  <a href="#como-usar">Como usar</a> ·
  <a href="#personalizar">Personalizar</a> ·
  <a href="#leve-de-verdade">Leve</a> ·
  <a href="#compilar">Compilar</a> ·
  <a href="#perguntas-frequentes">Perguntas</a> ·
  <a href="#como-contribuir">Contribuir</a>
</p>

<p align="center"><img src="docs/capturas/vitrine.png" alt="Relógio, calendário, tarefas, relógio de ponteiros, rede, sistema, nota, contagem regressiva, frases e atalhos sobre um fundo rosa e lilás"></p>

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

**Requisitos:** Windows 10 ou 11, 64 bits, ou [macOS 13 ou mais recente](#no-mac). Não precisa instalar mais nada.

1. Baixe o `mimo.exe` na [versão mais recente](https://github.com/emillybudri/mimo/releases/latest).
2. Abra. Aparecem um relógio, um calendário e uma lista de tarefas no canto da tela, e um ícone na bandeja (perto do relógio do Windows).
3. Clique com o **botão direito** num widget para mudar tema, tamanho, transparência e as opções dele. O ícone da bandeja adiciona widgets novos, troca o tema de todos e liga o **Iniciar com o Windows**.
4. Para arrastar os widgets pela tela, marque **Mover widgets**; desmarque quando terminar.

Os widgets ficam no fundo, atrás das janelas, como parte do papel de parede. Não aparecem na barra de tarefas nem no Alt+Tab. A interface segue o idioma do Windows (português ou inglês).

> [!NOTE]
> O executável não tem assinatura digital, então na primeira vez o Windows SmartScreen pode dizer que "protegeu o computador". Clique em **Mais informações → Executar assim mesmo**. O programa é compilado a partir deste repositório pelo [workflow de build](.github/workflows/build.yml).

### No Mac

Para Macs com chip Apple e Intel. Os widgets, os temas e o `mimo.ini` são os mesmos; o que muda é isto:

1. Baixe o `Mimo-macOS.zip` na [versão mais recente](https://github.com/emillybudri/mimo/releases/latest), abra e mova o **Mimo** para a pasta **Aplicativos**.
2. Abra. O ícone aparece na barra de menus, com o mesmo menu da bandeja do Windows. **Abrir ao iniciar a sessão** fica no lugar de **Iniciar com o Windows**.
3. Os dados ficam em `~/Library/Application Support/Mimo`. Para o modo portátil, ponha o `mimo.ini` ao lado do `Mimo.app`.

> [!NOTE]
> O app não é notarizado pela Apple, então o macOS bloqueia a primeira abertura. Vá em **Ajustes do Sistema → Privacidade e Segurança** e clique em **Abrir Mesmo Assim**.

Para desinstalar, desligue **Abrir ao iniciar a sessão**, escolha **Sair** e mova o `Mimo.app` para o Lixo, junto com a pasta dos dados, se quiser.

### Onde ficam os dados

Tudo mora em `%APPDATA%\Mimo`: o `mimo.ini` com as posições e opções, e um arquivo de texto para cada lista de tarefas, nota e lista de frases. São arquivos simples, que você pode abrir, copiar e guardar.

**Modo portátil:** ponha um `mimo.ini` (pode ser vazio) ao lado do `mimo.exe` e os dados passam a ficar nessa pasta. Bom para pendrive ou para guardar tudo junto numa pasta sincronizada.

### Desinstalar

Desligue **Iniciar com o Windows** no menu da bandeja, escolha **Sair** e apague o `mimo.exe` e, se quiser levar os dados junto, a pasta `%APPDATA%\Mimo`. O Mimo não grava mais nada no sistema.

### Personalizar

O `mimo.ini` é editado pelo próprio app, mas também pode ser editado à mão (**Editar configuração** no menu): o Mimo percebe quando você salva e recarrega sozinho. Dá para criar temas com as suas cores, trocar a fonte, mudar o tamanho e a largura de cada widget e muito mais. Todas as opções estão no [guia de configuração](docs/CONFIGURACAO.md), e há um exemplo completo em [exemplos/vitrine.ini](exemplos/vitrine.ini).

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

`--dados` (ou `--data`) usa outra pasta de dados, `--png` salva cada widget como imagem e fecha, `--esperar` (ou `--wait`) dá alguns segundos para os medidores coletarem amostras.

### No Mac

Precisa das ferramentas de linha de comando do Xcode (`xcode-select --install`).

```
sh build-mac.sh
```

O app sai em `dist/Mimo.app`. As opções acima também funcionam: `dist/Mimo.app/Contents/MacOS/mimo --dados pasta --png capturas`.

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
  mac/           a versão macOS de main, canvas, editor e das chamadas ao sistema
res/             ícone e informações de versão
tools/           medição, vitrine e geração do ícone
```

Um widget novo é uma classe que herda de `Widget`, implementa `Size()` e `Draw()` e entra na lista de `widgets.cpp`. Os widgets são os mesmos nos dois sistemas: `mac/win.h` traz os nomes do Windows que eles usam.

## Perguntas frequentes

<details>
<summary><strong>Deixa o computador lento ou gasta bateria?</strong></summary>

Não. Os widgets dormem até o conteúdo mudar, param com a tela apagada e rodam no modo econômico do Windows. Veja as medições acima.
</details>

<details>
<summary><strong>Ele se conecta à internet?</strong></summary>

Não. O Mimo nunca faz requisições de rede. O widget de rede só lê os contadores das suas placas, e **Sobre o Mimo** apenas abre esta página no navegador.
</details>

<details>
<summary><strong>Como mudo um widget de lugar?</strong></summary>

Marque **Mover widgets** no menu da bandeja ou do botão direito, arraste os widgets e desmarque depois, para não mexer neles sem querer.
</details>

<details>
<summary><strong>Posso ter vários relógios ou listas de tarefas?</strong></summary>

Sim. Use **Adicionar widget** ou **Duplicar** quantas vezes quiser. Cada um guarda as próprias opções e o próprio arquivo.
</details>

<details>
<summary><strong>Funciona com mais de um monitor?</strong></summary>

Sim. Os widgets podem ficar em qualquer monitor; a posição fica salva no `mimo.ini` em coordenadas da tela.
</details>

## Como contribuir

Relatos de problemas, ideias, temas e widgets novos são bem-vindos. Leia o [CONTRIBUTING.md](CONTRIBUTING.md) para começar e veja no [CHANGELOG.md](CHANGELOG.md) o que mudou em cada versão.

## Licença

Criado por [Emilly Budri](https://github.com/emillybudri). Licença [MIT](LICENSE): use, modifique e distribua à vontade, mantendo o aviso de copyright.
