# QUICK_SETUP_WINDOWS.md — sd2snes Library View

Resumo para configurar rapidamente um novo computador Windows.

## 1. Clonar

### Firmware

```powershell
git clone https://github.com/thiagoroly/sd2snes-library-view.git
cd sd2snes-library-view
git switch feature/library-view
git remote add upstream https://github.com/ludufre/sd2snes.git
git fetch upstream
```

### Web Manager

```powershell
git clone https://github.com/thiagoroly/sd2snes-manager-library.git
cd sd2snes-manager-library
git switch feature/library-index
git remote add upstream https://github.com/ludufre/sd2snes-manager.git
git fetch upstream
```

## 2. Versões conhecidas como funcionais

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

Estrutura sugerida:

```text
C:\Users\<USER>\Tools\
├── node-v22\
├── make-4.4.1\
├── mingw64-gcc10\
├── gcc-arm-none-eabi-10.3-2021.10\
└── snescom-1.8.1.1\
```

## 3. PATH no Git Bash

```bash
export PATH="/c/Users/<USER>/Tools/snescom-1.8.1.1:$PATH"
export PATH="/c/Users/<USER>/Tools/mingw64-gcc10/bin:$PATH"
export PATH="/c/Users/<USER>/Tools/gcc-arm-none-eabi-10.3-2021.10/bin:$PATH"
export PATH="/c/Users/<USER>/Tools/make-4.4.1/bin:$PATH"
```

Adicionar Node/pnpm se necessário.

Validar:

```bash
node --version
pnpm --version
python --version
gawk --version
make --version
gcc --version
arm-none-eabi-gcc --version
snescom --version
sneslink --version
```

## 4. snescom 1.8.1.1

Fonte usada:

```text
https://bisqwit.iki.fi/src/arch/snescom-1.8.1.1.tar.gz
```

No Makefile adicionar:

```make
CPPFLAGS += -DWIN32
```

Se `std::tmpfile()` falhar com `permission denied` no MinGW/MSVCRT, usar helper Windows com `_tempnam` + `fopen` e remover o arquivo temporário após uso.

## 5. Tools host

Na raiz do firmware:

```bash
make -C utils
gcc src/utils/genhdr.c -o src/utils/genhdr
```

## 6. `fpga_mini.bi3`

Necessário em:

```text
verilog/sd2snes_mini/fpga_mini.bi3
```

Esperado:

```text
size: 56944 bytes

SHA-256:
da699661ecdbb506faba84533ccc96c2d6db8aac2a51381a81128b9af8362787
```

Não copiar para o SD; é dependência de build.

## 7. Build firmware

```bash
make -C snes
make -C src CONFIG=config-mk3
make -C src CONFIG=config-mk3-stm32
```

Ou, quando tudo estiver configurado:

```bash
make mk3-fw
```

Checagem:

```bash
wc -c snes/menu.bin snes/m3nu.bin snes/igmenu.bin
grep -nE 'ERROR|overflow|undefined|Organization' snes/link.log
```

Stage 8 esperado:

```text
menu.bin   262144
m3nu.bin   262144
```

## 8. Build Web Manager

```bash
pnpm install
pnpm test
```

Depois executar o build Angular/script do projeto.

## 9. Branches corretos

```text
Firmware:
feature/library-view

Web Manager:
feature/library-index
```

Não desenvolver diretamente em `master` ou `main`.

## 10. Primeira verificação em qualquer máquina nova

```bash
git status
git branch -vv
git remote -v
```

Leia `AGENTS.md` antes de alterar arquitetura, formato do índice ou layout de memória.
