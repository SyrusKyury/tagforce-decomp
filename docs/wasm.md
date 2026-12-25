# Alvo WebAssembly (wasm32)

Decisão (2026-12-20): o port passa a ter dois alvos, Linux i386 (referência de regressão) e wasm32 (navegador, portanto
Windows/macOS/Linux sem build nativo). Motivo: wasm32 tem ponteiros de 4 bytes, como a PSP, então as structs mantêm o
layout e não é preciso o refactor para endereços guest a 32 bits que o x64 exigiria (`tools/audit_host_width.py`:
581 conversões ponteiro↔inteiro, 39 arquivos que não compilam).

## Estado

| Item | Resultado (observado) |
|---|---|
| `make wasm-check`: os 783 `src/*/*.c` para wasm32 (emcc 7.0.5) | 783 / 783, com os controles de layout dos headers (`ds_state_size_check` etc.) passando |
| `sizeof(DsState)` no wasm32 | `0x2EC`, igual à PSP |
| `make wasm-web`: probe (`platform/web/probe*.c`) em `build/web/` | roda no node e imprime `layout checks: OK` |
| `platform/web/index.html` | carrega `probe.js` ou `tagforce.js`; precisa de http (`make wasm-serve`) |
| Dados dos 23 módulos em assembler wasm32 (`tools/host_data.py --selftest-wasm <m>`) | 23 / 23 montam com emcc; BOOT, libduel_eng, libtitle, libcharalist, libhtml_view: 0 palavras diferentes do ELF |
| Jogo completo em wasm | **não ligado ainda** |

O clang é mais estrito que o gcc: erros de tipo ponteiro/inteiro dos rascunhos viram avisos por flag (`tools/wasm_build.py`),
sem mexer em `src/`.

## Usar

    source ~/opt/emsdk/emsdk_env.sh        # emsdk em ~/opt/emsdk (git clone + ./emsdk install latest)
    make wasm-serve                        # build/web em http://localhost:8000/index.html

## O que falta para o jogo completo (ordem sugerida)

1. ~~Dados dos módulos~~ (feito): `host_data.generate(m, wasm=True)` emite `.section .data.hmd_<m>` / `.bss.hmb_<m>`, `.size` em todo rótulo, `.functype name () -> ()` para as funções apontadas e rótulos locais `L_XXXXXXXX` como símbolos. Falta ainda ligar com os objetos C (`cdefs`, `defsyms`).
2. **Link**: `tools/host_link.py` usa `ld -r`, `--defsym`, simbolos fracos e version script (ELF/GNU ld). Trocar por `wasm-ld`
   (via emcc) mantendo a regra de nomes duplicados por módulo.
3. **Plataforma web** (`platform/web/`, mesma API de `platform/pc`): GE → WebGL2 (reuso de `ge.c` em GLES3), áudio WebAudio/SDL3,
   mídia sem processo ffmpeg (WebCodecs ou ffmpeg.wasm), arquivos da ISO por seletor de arquivo (leitura em pedaços,
   sem carregar 700 MB), loop principal sem bloqueio (Asyncify ou threads com SharedArrayBuffer + COOP/COEP).
4. Rodar o duelo e a história em wasm e comparar contra o build Linux.

## Riscos conhecidos do wasm

- `call_indirect` confere a assinatura exata: os rascunhos do decomp convertem ponteiros de função entre tipos
  (K&R, retorno `void` contra `int`). Usar `-sEMULATE_FUNCTION_POINTER_CASTS=1` e conferir a lentidão.
- `.functype name () -> ()` nos dados é só para o montador; o wasm-ld avisa quando a assinatura real difere.
- `__start_hmd_<m>`/`__stop_*` (reset do `.data` do gmodule em `module.c`) não existem no wasm-ld: emitir rótulos de início/fim.
- `host_link.py` usa `objcopy --weaken/--globalize/--redefine-sym` e `ld -r --defsym`; o `llvm-objcopy` não cobre tudo em objetos wasm.

- Uma struct passada por valor viaja como endereço, mesmo de 4 bytes: se a função declara `unsigned int`, recebe o endereço. O gcc i386 e o PSP passam
  a palavra. `duel_088AFD5C` recebia eventos errados por isso (`EVENT_WORD` em `duel_draws.c` e `effects_x.c`); `tests/game-duel/test_random_duels.py`
  compara duelos inteiros entre i386 e wasm.

## Estado atual (2026-12-21)

O port roda no navegador até a história (título, menu, nome, campo, diálogos). Pendente: áudio (dispositivo nulo),
vídeo PMF (sem decodificador: a abertura termina na hora), salvamento no IndexedDB (não verificado), duelo (renderiza,
mas o enquadramento parece cortado e o fluxo trava).

### Ferramentas de teste da página (`platform/web/index.html`)

- **instant text**: força a velocidade de texto instantânea do jogo (`host_text_instant`, `src/BOOT/cfg.c` só fora do mwcc).
- **Save report**: log + estado das threads. **Dump memory**: toda a memória wasm em gzip.
- `?env=NOME=VALOR,...` na URL repassa variáveis `TAGFORCE_*` ao jogo.

### Armadilhas encontradas

- O jogo distingue ponteiro de id por `valor >= 0x8000000` (78 lugares): o link usa `-sGLOBAL_BASE=134217728`.
- A newlib do jogo intercepta `vfprintf`/`vsnprintf`/`fread`: o código da plataforma não pode usá-los (`dprintf` próprio
  em `web_host.c`, `open`/`read` em vez de `fopen`/`fread`).
- Callbacks declarados `void f();` e definidos com parâmetros: referências só de endereço usam a assinatura real
  (`WasmObj.retype`); um wrapper com a assinatura do chamador perdia os argumentos.

## Armadilhas de ABI que o MIPS escondia (duelo)

No MIPS uma chamada indireta ou uma struct pequena passam tudo em registradores; em wasm a assinatura conta.
Encontrados no tutorial/duelo (todos corrigidos só no ramo `#ifndef __MWERKS__`):

- **Struct com bitfield por valor** (`DdLoc`, `DdLoc2`, `DdPos`) vira ponteiro em wasm. Quem chama por ponteiro de
  função com inteiros (`dd_event_dispatch` → `dd_ev_24/25/26/27/32/52`) ou recebe a struct como número
  (`tut_card_filter`) lê lixo. Correção: wrappers com `int` / leitura via ponteiro.
- **Callback declarado `(void)` mas chamado com os registradores do chamador** (`dd_act_filter` →
  `tut_action_filter(player, zone, idx, kind)`): em wasm os argumentos chegam 0. Correção: passar os argumentos.
- Varredura feita: declarações de função com struct/escalar divergentes entre arquivos, chamadas indiretas
  `(void)`/`()`, callbacks registrados entre módulos, funções `void` cujo retorno é usado (só repasses de exports).
  Nada mais encontrado; sintoma típico de um novo caso: ação aceita pela UI mas rejeitada/ignorada.

## Audio (browser)

`platform/web/web_audio.c` mantém um anel de 8192 frames estéreo S16 (44,1 kHz) por canal na memória compartilhada;
o `ScriptProcessor` de `Module.webAudioAdd` (pre.js, thread principal) mistura os anéis. O escritor bloqueia com o
anel cheio (ritmo do jogo como no PSP); se nada consome (AudioContext suspenso antes da primeira tecla), descarta o
áudio e dorme a duração do bloco. `Module.webAudioStats` {calls, frames, peak} serve de diagnóstico. Filmes PMF
continuam sem áudio (decodificação pendente).

## Música (Atrac3+) no navegador

`tools/wasm_ffmpeg.sh` compila o decodificador atrac3plus do libavcodec (FFmpeg n7.1.1, LGPL, só WAV/OMA + atrac3/3p)
para wasm em `build/ffmpeg/install` (fora do repositório). `tools/wasm_link.py` o liga quando existe e compila
`platform/web/web_atrac.c` com `-DHAVE_FFMPEG_AT3`; `platform/pc/atrac.c` chama `web_at3_decode` (RIFF/AT3 na memória →
s16 estéreo 44,1 kHz, bloco `SDL_malloc`). Sem as bibliotecas a música fica muda. Armadilhas:
- não chamar `avformat_find_stream_info`: os argumentos do `av_log` formatam float com o `snprintf` do newlib do jogo,
  que recursa sem fim (a mesma interposição de `fread`/`vfprintf`);
- sem decodificador de vídeo os filmes PMF terminam de imediato (`mpeg.c`), com ou sem áudio.

## Estado dos módulos entre cargas

Os gmodules estão ligados num só binário. `mod_reset` (platform/pc/module.c) restaura `.data` e zera `.bss` de cada
módulo a cada `sceKernelLoadModule`; no wasm isso inclui as globais dos `src/*.c` (faixas por módulo lidas do mapa do
link, `build/wasmhost/cranges.json`, relink automático na primeira vez). Sem isso o filtro de ações do tutorial
(`dd_act_filter`) continuava ativo nos duelos normais.

## Outras notas

- Saves: `open/read/write/rename` diretos (o backend de arquivos do SDL usa o `fread` interposto do jogo).
- Fontes: `platform/pc/font.c` tem fontes de reserva (DejaVu, Droid Sans Fallback) para ★, kana e CJK; no navegador
  vão no pacote de dados.
- Velocidade: seletor 1x–8x (`host_set_speed`, relógio do vblank). Retornos de `void` usados por chamadores indiretos:
  `build/wasmhost/retyped_void.txt` lista os casos.
- Verificação do ramo PSP: o fonte pré-processado com `-D__MWERKS__` dos arquivos `src/` alterados é idêntico ao do
  HEAD (as mudanças ficam em `#ifndef __MWERKS__`); `make check-all` precisa do toolchain (`tools/setup_toolchain.sh`).

## Áudio em velocidade 2x/4x/8x

O seletor de velocidade acelera só o relógio de vblank (`host_set_speed`); a saída de áudio continua ligada ao tempo real
pelo anel (`web_audio.c`). Para a música e os sons acompanharem o jogo, o mixer de `platform/web/pre.js` consome `sp`
quadros do anel por amostra de saída (média de `sp` amostras, o som sobe `sp` vezes de tom, como num avanço rápido) e
`index.html` informa a velocidade em `Module.webAudioSpeed`. Medido a 2x: o anel da música entrega os 44,1 kHz
inteiros; o segundo anel (efeitos) entrega ~60% e fica em silêncio nos vazios. O produtor é uma thread do jogo no
escalonador cooperativo, que a 2x disputa tempo com o loop principal (código em `-O0`).

## Otimização do código do jogo

O código do jogo é compilado com `-O1` (padrão). `WASM_OPT="-O0"` (ou outra flag, separada por espaço) o troca. O link
com `-O1` falhava (`undefined symbol: duel_088A8B94` em `libduel_eng/effects_088AF390.o`) porque o clang elimina um
`static` que outro arquivo do módulo chama pelo nome; `__attribute__((used))` (só fora do mwcc) o mantém. Um `static`
assim, se aparecer outro, tem o mesmo conserto. `WASM_OUT` e `WEB_OUT` escolhem outras pastas de saída (uma segunda
compilação ao lado, sem tocar a primeira).

### Carregamentos, dissolvências e esperas

A opção da página "Fast loading and fades" (padrão ligada; no build nativo fica desligada) faz três coisas, todas só no
port (`#ifndef __MWERKS__`, a comparação byte a byte não muda):

- enquanto o ícone de carregamento (Ojama Yellow no disco, `gfx_overlay_enable` em `src/BOOT/main.c`) está aceso, o jogo
  roda a 8x (`host_loading`, `platform/pc/kernel.c`); acima disso o tempo não cai, porque os quadros extras tomam a CPU do
  carregamento (medido: 8x ≈ 1 s; 64x ≈ 1,7 s) e a leitura do disco pesa 22 ms de 1,7 s;
- as dissolvenças (`fade_start`/`fade_start_in`, `src/BOOT/fade.c`) duram um quarto dos quadros;
- o "espere N quadros" dos roteiros da história (`op_wait`, `src/libstory/s_vmops.c`) também.

Ainda lento: o título com a data ("1st May (Mon.) Transference first day.", cerca de 5 s no início de "Start from Part 1");
não passa por nenhuma das três.

### Velocidade 4x/8x (medido)

- **Vídeo:** o navegador mostra no máximo um quadro por atualização da tela e bloqueia o jogo nisso, o que limitava
  qualquer velocidade a ~2x numa tela de 144 Hz. `ge.c` agora só chama `host_present` a cada `host_speed()` quadros
  (o desenho continua em todos). Medido num Chromium com GL por software (pior caso): `polls/s` do pad 24 → 40/48/59
  a 2x/4x/8x.
- **Áudio:** a música só chega inteira até 2x (44,1 kHz por anel); a 4x entrega ~100% (música) / 56% (efeitos) e a 8x
  ~48%/33%, o que soava como "a scatti". A causa provável é o escalonador cooperativo (`kernel.c`): a thread principal
  quase não bloqueia em velocidades altas e a thread de áudio tem pouco tempo. Por isso o mixer limita o consumo a 2x
  (`Math.min(speed, 2)` em `pre.js`): suave, mas fora de sincronia acima de 2x.
- Medições: `web_frames` e `web_pad_polls` (exportadas) dão quadros apresentados e leituras do pad.

## Texturas extraídas (patches gráficos)

`texmod.c` (`texmod_dump_prepare/commit`, chamadas de `tex_get` em `ge.c`): toda textura decodificada que nenhuma mod
substitui é gravada uma vez em `$TAGFORCE_ASSETS/textures/<chave><hash>.png` com o nome xxh64/ignoreAddress do PPSSPP e uma
linha em `textures.ini`, então a pasta já é uma mod. Nunca sobrescreve (um arquivo existente é pulado), escreve via
`.tmp` + `rename`, limite de 60000 arquivos por execução, desligado com `TAGFORCE_ASSETS=0`. No navegador `/assets` e
`/mods` são IDBFS (persistem; sincronizados a cada 15 s); a página tem "Export textures" (tar) e "import mod" (pasta).
Observado: PNGs RGBA válidos, 8 entradas mantidas após recarregar, mod importada carregada ("mod t1, 5 textures").
Os PNGs são lidos com `open/read` + `png_image_begin_read_from_memory` porque o `fopen/fread` do libpng cai nos
interpostos do jogo. Vídeos (só Linux, `mpeg.c`): `assets/movies/<nome>.mp4` = o H.264 do PMF copiado com `ffmpeg -c copy`
na primeira exibição e nunca substituído; não há ganho de tamanho (92% do PMF) e o navegador ainda lê o PMF.

### Menu Graphics: texturas (patches = packs do PPSSPP)

`platform/web/textures.js` + menu em `index.html`: "Install patch" lê um zip (deflate ou store, lazy por entrada), acha o
`textures.ini` mais raso e grava a pasta dele em OPFS `tagforce-assets/packs/<nome>/`; `packs.json` guarda ordem e
desligados. `pre.js` copia os ativos para `/mods/<nome>` (MEMFS) antes de iniciar e escreve `/mods/mods.txt` (o último
instalado vence). "Export textures in use" empacota `/assets/textures` (IDBFS) num zip store; "Extract all game images"
roda `prepare.js` (Worker; ISO9660 + EHP + GIM + CIP em JS, PNG sem perdas, filmes em `.h264`) e devolve um zip.
`texmod.c` também aceita `<chave16><hash8>.png` na pasta sem linha no ini, como o PPSSPP.
Testado: patch de 5 PNGs (só as modificadas + textures.ini) instalado por `TX.install`, página recarregada, o logo da
Konami e o fundo apareceram azulados. Não resolvido: nomes de arquivo do disco -> hash (os atlas são usados em
pedaços, então a impressão de um arquivo não é a de uma textura); packs de 1,5 GB não cabem na memória do navegador.

## A página (platform/web/index.html + ui/)

A página é só uma casca (cabeçalho, tela do jogo, controles rápidos, legenda das teclas, console). `ui/core.js` desenha
os menus, os controles rápidos e a legenda a partir do que `ui/features/*.js` registra com `TF.add({...})`; `tools/wasm_build.py`
copia `ui/` para `build/web/ui` e escreve `ui/manifest.json` (primeiro `lib/*.js`, depois `features/*.js` por nome), então
**um arquivo novo em `ui/features/` aparece sozinho** na página (nada mais a editar). Campos de uma feature: `id`, `group`
(vira um menu no topo), `section`, `quick` (também nos controles abaixo da tela), `kind` (`button`, `toggle`, `select`,
`file`, `panel`), `needs` (`running` ou `disc`: o item fica desabilitado até lá), `order`, `label`, `hint`, `icon`, e
`run()` / `set(v)` / `onFiles(files)` / `render(box)`. Eventos: `TF.on('running'|'phase'|'change'|'ready', fn)`;
`TF.get/set` guardam preferências em localStorage; `TF.log`, `TF.status`, `TF.download` completam a API. `TF.input` guarda os botões do PSP com tecla e botão de gamepad configuráveis (menu Controls, `ui/features/25-controls.js`); com o jogo rodando as barras se escondem e voltam com o ponteiro nas bordas.
Visual (tendências de 2026): tokens `oklch` com `light-dark()` (segue o tema do sistema), barra superior em vidro com
`backdrop-filter`, menus com a API nativa `popover`, container queries na legenda, sem bibliotecas.

## O mouse (F335)

Da página ao jogo, um evento passa por quatro lugares e só o último sabe o que ele significa:

1. `ui/lib/mouse.js` escuta `#view` e envia posição, botões, roda e saída, sem interpretar nada. A posição vai como fração da
   figura (uma caixa de 4800 x 2720), então zoom, densidade e tamanho da janela não importam. O botão apertado captura o ponteiro
   (`setPointerCapture`): um arrasto que sai da figura ainda termina. Toque e caneta são ignorados; Ctrl com a roda continua sendo
   o zoom da página.
2. `web_pointer_*` em `web_host.c` repassa para `host_pointer_post_*` (`platform/pc/pointer.c`), que põe os botões em uma fila entre
   threads. A janela SDL e a X11 chamam as mesmas funções.
3. A cada leitura do pad, a thread do jogo chama `host_pointer_begin_frame`, que transforma a fila em um retrato do quadro em pixels
   do jogo (480 x 272), igual até a leitura seguinte. Um clique vale para um quadro só: durante um fade ele se perde.
4. A tela que lê o pad olha o retrato e **toma** o clique (`host_pointer_take`), e então faz o que o botão do pad faria. Esse código
   está em `src/` dentro de `#ifndef __MWERKS__`. O botão direito que nenhuma tela reserva (`host_pointer_own`) vira o botão de
   cancelar; o esquerdo nunca vira o de confirmar.

De volta, `web_pointer_hint` diz à página o que está sob o ponteiro (normal, clicável, recusado, arrastando, ocupado ou escondido)
e `ui/lib/cursor.js` troca a imagem. Enquanto um filme toca, `host_pointer_movie_frame` substitui o passo 3.

Preferências: `TF.get('mouse')` e `TF.get('cursor')`; a imagem do jogador fica em `cursor-image`, também no localStorage. `?env=TAGFORCE_MOUSE=0` desliga
o mouse no jogo. Para testar: `TAGFORCE_POINTER="poll:x,y:botões[:polls][:roda],..."` toca um mouse escrito em pixels do jogo, e
`tools/wasm_drive.py --mouse "240,136,left;400,60,wheel-2"` usa eventos de verdade do navegador. Os testes sem disco são
`python3 tests/pointer/run.py --all` ([tests/pointer](../tests/pointer/README.md)). O projeto completo está em
[features/F335](features/F335/FEATURE.md).
