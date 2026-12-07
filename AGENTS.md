# AGENTS.md — sd2snes / FXPAK Pro Library View

> Contexto consolidado para agentes de IA e novos ambientes de desenvolvimento.
> Estado: 2026-08-21.

## 1. Objetivo

Adicionar uma Library View baseada em metadados ao sd2snes+/FXPAK Pro sem remover o file browser tradicional.

Fluxo:

1. O Web Manager escaneia ROMs e consulta o GameDB.
2. Gera `/sd2snes/library.idx`.
3. O firmware MCU lê o índice.
4. O menu SNES apresenta uma biblioteca virtual.
5. Ao escolher um item, ele é resolvido para o caminho real da ROM.
6. O fluxo existente de boot continua responsável por carregar ROM e aplicar IPS/BPS.

Princípios:
- file browser tradicional deve continuar funcional;
- complete ROM hacks são jogos independentes;
- patches IPS/BPS existentes devem continuar funcionando;
- favoritos apontam para uma release exata;
- Region/Revision são preferências de seleção, não campos de sort;
- alvo principal: FXPAK Pro / MK3.

## 2. Repositórios e branches

### Firmware
Pessoal:
`https://github.com/thiagoroly/sd2snes-library-view`

Remotes:
```text
origin   https://github.com/thiagoroly/sd2snes-library-view.git
upstream https://github.com/ludufre/sd2snes.git
```

Branches:
```text
master                       baseline local
fix/windows-firmware-build   checkpoint do desenvolvimento/build Windows
feature/library-view         branch atual de desenvolvimento
```

Upstream relevante:
```text
upstream/master
tag v1.11.2-br-v2.15
```

### Web Manager
Pessoal:
`https://github.com/thiagoroly/sd2snes-manager-library`

Remotes:
```text
origin   https://github.com/thiagoroly/sd2snes-manager-library.git
upstream https://github.com/ludufre/sd2snes-manager.git
```

Branches:
```text
master                  checkpoint local
feature/library-index   branch atual
```

Base upstream:
```text
upstream/main
```

## 3. Modelo da Library

Hierarquia:
```text
Game
└── Region
    └── Release
```

Agrupamento canônico:
```text
GameMatch.id = game.id
```

O índice usa `group_id` compacto derivado do `gamedbId`.

Preferência regional padrão:
```text
USA > Japan > Europe > World > outras
```

Revisão:
```text
revision:
0   original / Rev0
1   Rev1
...
255 desconhecida / N/A

release_kind:
0 UNKNOWN
1 NORMAL
2 SPECIAL
```

Regras:
- SPECIAL usa revision 255;
- label especial fica em `release_label`;
- release SPECIAL não deve vencer revisão NORMAL por preferência Latest/Original.

Preferência:
```text
Latest
Original
```

Sort:
```text
Name
Genre
Year
Developer
Players
Special Chip
```

Cada campo ASC/DESC. `Name ASC` é tie-breaker implícito. Unknown sempre no fim.

Busca:
- substring;
- case-insensitive;
- incremental;
- preserva sort;
- editor via controle;
- 12 caracteres.

## 4. `library.idx` v1

Magic:
```text
S2LIBIDX
```

Header: 32 bytes.
Record: 48 bytes.

Record:
```text
path
title
developer
genre
special_chip
players
region
release_label
group_id
year
revision
release_kind
flags
players_max        u8
genre_rank         u16
developer_rank     u16
special_chip_rank  u16
```

Arquivo:
```text
/sd2snes/library.idx
```

Também existe:
```text
/sd2snes/library.dirty
```

## 5. Stages implementados

Stage 1:
- entrada Library;
- diretório virtual em SRAM;
- `record_no` oculto;
- marcador `@LIBRARY`;
- resolução de path;
- preferências Region/Revision.

Stage 2:
- fallback de regiões raras;
- seis campos de sort.

Stage 3:
- busca incremental case-insensitive;
- editor pelo controle;
- buffer `$FF0780..$FF078F`.

Stage 4:
- R abre Versions;
- comando MCU `0x3E`.

Stage 5:
- metadata row na linha 27;
- comando MCU `0x3F`;
- buffer `$FF0790..$FF07FF`.

Stage 6:
- marcador de versão preferida;
- cover cache;
- seleção por record_no exato.

Stage 7:
- missing/incompatible/corrupt/I/O/stale;
- `f_stat` e fallback de path;
- Versions ignora ROM ausente;
- `library.dirty`;
- escrita segura e verificação do índice;
- atualização automática.

Stage 8:
expansão do menu de 128 KiB para 256 KiB por overflow.

Mapa planejado:
```text
C0      código principal
C1      tabelas/menu auxiliar
C2      pool multilíngue
C3-C7   browser/Library strings
C8      ROOT_DIR
C9      covers
CA      Library scratch/GameInfo tiles
CB      GameInfo tilemap
CC-CF   menu SFX
```

`igmenu.bin` continua independente em runtime.

IMPORTANTE: Stage 8 compila/linka, mas ainda NÃO está validado em hardware.

## 6. Web Manager — estado

Stack conhecida:
```text
Angular 21.2.x
TypeScript 5.9.x
RxJS 7.8.x
Vitest 4.x
pnpm 11.1.3
Node 22.x
```

Arquivos relevantes:
```text
web/src/app/core/models.ts
web/src/app/core/library-store.ts
web/src/app/core/gamedb.service.ts
web/src/app/core/library-index.ts
web/src/app/lib/gamedb.js
```

Fixes realizados:
- JSDoc releaseDescriptor;
- Transloco test provider;
- priorização de `romRow.romName`;
- regression test.

Validação:
```text
393+ testes OK
Angular build OK
build.sh --skip-install OK
```

Teste real Mega Man X:
```text
Europe  Mega Man X  NORMAL Rev0
USA     Mega Man X  NORMAL Rev0
USA     Mega Man X  NORMAL Rev1
Japan   Rockman X   NORMAL Rev0
Japan   Rockman X   NORMAL Rev1
```

Todos no mesmo `group_id`.

Metadata:
```text
Capcom
Platform
1994
1 player
```

A geração de `library.idx` é considerada validada.

## 7. Toolchain Windows conhecido como funcional

```text
Node                     22.22.0
pnpm                     11.1.3
Python                   3.11.9
gawk                     5.4.x
GNU Make                 4.4.1
WinLibs/MinGW GCC        10.5.0
ARM GCC                  10.3-2021.10
snescom / sneslink       1.8.1.1
```

Estrutura usada:
```text
C:\Users\<USER>\Tools\
├── node-v22\
├── make-4.4.1\
├── mingw64-gcc10\
├── gcc-arm-none-eabi-10.3-2021.10\
└── snescom-1.8.1.1\
```

PATH no Git Bash:
```bash
export PATH="/c/Users/<USER>/Tools/snescom-1.8.1.1:$PATH"
export PATH="/c/Users/<USER>/Tools/mingw64-gcc10/bin:$PATH"
export PATH="/c/Users/<USER>/Tools/gcc-arm-none-eabi-10.3-2021.10/bin:$PATH"
export PATH="/c/Users/<USER>/Tools/make-4.4.1/bin:$PATH"
```

Validar:
```bash
node --version
pnpm --version
make --version
gcc --version
arm-none-eabi-gcc --version
snescom --version
sneslink --version
python --version
gawk --version
```

## 8. snescom 1.8.1.1 no MinGW

Fonte:
```text
https://bisqwit.iki.fi/src/arch/snescom-1.8.1.1.tar.gz
```

O fonte verifica `WIN32`, enquanto MinGW normalmente define `_WIN32`.

Adicionar no Makefile:
```make
CPPFLAGS += -DWIN32
```

Também houve falha de `std::tmpfile()` no MSVCRT (`permission denied`).

Foi necessário usar helper Windows com `_tempnam` + `fopen`. Em uma implementação nova, remover o temp file após uso.

Após build:
```bash
snescom --version
sneslink --version
```

Esperado: `1.8.1.1`.

## 9. Tools host do firmware

```bash
make -C utils
```

Isso gera `bin2c`, `rle`, etc.

`genhdr` é separado:
```text
src/utils/genhdr.c
```

Compilar:
```bash
gcc src/utils/genhdr.c -o src/utils/genhdr
```

## 10. `fpga_mini.bi3`

Necessário para:
```text
src/config-mk3
src/config-mk3-stm32
```

Caminho:
```text
verilog/sd2snes_mini/fpga_mini.bi3
```

Não é distribuído separadamente no pacote MK3.

Foi extraído comparando `firmware.im3` e `firmware.stm` oficiais da release `v1.11.2-br-v2.15`.

Dados:
```text
size       56944 bytes
decoded RBF 153592 bytes

SHA-256:
da699661ecdbb506faba84533ccc96c2d6db8aac2a51381a81128b9af8362787

offset IM3: 0x1E52C
offset STM: 0x1E88C
```

É build-time only. NÃO copiar para o SD.

Alternativa: gerar via Quartus:
```bash
make -C verilog/sd2snes_mini mk3
```

## 11. Build rápido do firmware

Host tools:
```bash
make -C utils
gcc src/utils/genhdr.c -o src/utils/genhdr
```

SNES:
```bash
make -C snes
```

Esperado Stage 8:
```text
snes/menu.bin    262144
snes/m3nu.bin    262144
snes/igmenu.bin  ~21 KiB
```

Checar:
```bash
grep -nE 'ERROR|overflow|undefined|Organization' snes/link.log
```

MK3 LPC:
```bash
make -C src CONFIG=config-mk3
```

Saída:
```text
src/obj-mk3/firmware.im3
```

MK3 STM32:
```bash
make -C src CONFIG=config-mk3-stm32
```

Saída:
```text
src/obj-mk3-stm32/firmware.stm
```

Completo:
```bash
make mk3-fw
```

## 12. Erros de build já resolvidos

### `../utils/bin2c: No such file or directory`
```bash
make -C utils
```

### `cfgware undeclared`
Uma tentativa falha deixou `src/obj-mk3/cfgware.h` vazio.

```bash
rm -f src/obj-mk3/cfgware.h
make -C src CONFIG=config-mk3
```

### `utils/genhdr: No such file or directory`
```bash
gcc src/utils/genhdr.c -o src/utils/genhdr
```

### `discarded-qualifiers` em `library_view.c`
`blank_size` deixou de ser `const`, pois `sram_writeblock()` aceita `void *`.

### `format-truncation` em Versions
Formato limitado:
```c
"%c [%.23s] %.95s - %.128s"
```

### `format-truncation` em metadata
Campos foram limitados explicitamente para caber em `line[112]`.

### `.ARG_VERSION`
Aviso observado:
```text
/usr/bin/sh: line 1: .ARG_VERSION: No such file or directory
```

Não bloqueou o build e foi gerado:
```text
VERSION 1.11.2-br-2.15
```

## 13. SNES linker

Antes do Stage 8:
```text
Page C0 doesn't have ...
Page C1 doesn't have ...
```

Depois:
`link.log` sem ERROR/overflow/undefined/Organization.

Muitos branch warnings são preexistentes no baseline do snescom 1.8.1.1. Não assumir automaticamente regressão.

## 14. Build validado em 2026-08-20

Hashes:
```text
menu.bin / m3nu.bin
939f9ad48800f3eed9d4566667842eacde088325156227ef9ce0cf17517254eb

igmenu.bin
b14dcd9ca7f0cf7a25d9d4abead5b0cd33ba503431ac48acea603f18ad34f66d

firmware.im3
50ac664c21514373685afe2157a0c37798eaa5fdce37a96423fa6d482dbc7b88

firmware.stm
d9c86311cc749af0d8da119d460a8d7734ddc9ce034cba0996673fe0b70c697b
```

Tamanhos:
```text
menu.bin    262144
m3nu.bin    262144
igmenu.bin   21285
```

Headers:
```text
firmware.im3  SNS3
firmware.stm  STM3
```

## 15. Estado do teste em hardware

Hardware:
```text
FXPAK Pro + SNES original
```

Cartão antigo oficial funciona normalmente.

Primeiro teste customizado:
- cartão secundário;
- `sd2snes` baseado no cartão antigo;
- uma ROM;
- substituídos `menu.bin`, `m3nu.bin`, `firmware.im3`, `firmware.stm`;
- `igmenu.bin` foi adicionado.

Resultado:
```text
tela preta
reset apenas pisca rapidamente
```

Restaurando os quatro arquivos antigos, o FXPAK voltou a funcionar normalmente, incluindo splash de homenagem ao ikari e execução da ROM.

Interpretação:
o teste misturou infraestrutura antiga com firmware/menu atual. Ainda não prova que Stage 8 é a causa.

Próximo teste correto:
1. cartão secundário limpo;
2. pacote oficial `v1.11.2-br-v2.15` completo;
3. uma ROM;
4. testar baseline puro;
5. depois introduzir custom firmware;
6. depois custom `m3nu.bin`;
7. por último `library.idx`.

Não usar coleção principal durante debug.

## 16. Git / PR

Branches de trabalho:
```text
firmware: feature/library-view
web:      feature/library-index
```

Não desenvolver em master/main.

Quando estiver estável:

Firmware:
```bash
git fetch upstream
git switch -c pr/library-core upstream/master
```

Web:
```bash
git fetch upstream
git switch -c pr/library-index upstream/main
```

Trazer apenas commits necessários com `cherry-pick`.

Evitar PR gigante. Possível divisão:
```text
pr/library-core
pr/library-ui
pr/menu-memory-layout
pr/windows-build
pr/library-index-generator
```

## 17. Quick start em novo PC

Firmware:
```bash
git clone https://github.com/thiagoroly/sd2snes-library-view.git
cd sd2snes-library-view
git switch feature/library-view
git remote add upstream https://github.com/ludufre/sd2snes.git
git fetch upstream
```

Web:
```bash
git clone https://github.com/thiagoroly/sd2snes-manager-library.git
cd sd2snes-manager-library
git switch feature/library-index
git remote add upstream https://github.com/ludufre/sd2snes-manager.git
git fetch upstream
```

Configurar as versões descritas neste documento.

Firmware:
```bash
make -C utils
gcc src/utils/genhdr.c -o src/utils/genhdr
# colocar fpga_mini.bi3 validado no caminho correto
make -C snes
make -C src CONFIG=config-mk3
make -C src CONFIG=config-mk3-stm32
```

Web:
```bash
pnpm install
pnpm test
```

## 18. Prioridade atual

1. validar pacote oficial `v1.11.2-br-v2.15` puro no hardware;
2. isolar MCU vs Stage 8/menu;
3. corrigir boot;
4. validar browser tradicional;
5. ROM normal;
6. Library mínima com Mega Man X;
7. Region/Revision/Versions;
8. Search/Sort/Metadata;
9. Favorites;
10. IPS/BPS;
11. MSU-1;
12. complete hacks;
13. preparar PRs.

Regra de ouro: não adicionar features novas antes de estabilizar o boot real do Stage 8.
