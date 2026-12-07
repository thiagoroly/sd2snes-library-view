# Investigação do boot MK3 no Stage 8

## Resultado

O pacote oficial v1.11.2-br-v2.15 usa um menu de 128 KiB. O build Linux do Stage 8 usa 256 KiB, com dados do linker em C0–C2 e C3 inteiro preenchido com FF. O MCU transmite até EOF e o decoder do FPGA base endereça C0–CF sem um limite em 128 KiB. O primeiro carregamento de diretório usa texto de C2 antes da primeira listagem. Causa física ainda em aberto. H1 verifica o efeito do comprimento físico usando o menu oficial.

## Revisões e proveniência

| Checkout | Ref | HEAD |
| --- | --- | --- |
| Firmware custom | feature/library-view | `333d3ea04d1910ee622c1f0f5f774f1ab10535b6` |
| Manager | feature/library-index | `e58721095f7b47174c6fe22f1830193bec2c19ea` |
| Upstream de firmware | tag v1.11.2-br-v2.15 | `a99fe1702ffbaacfe8ae9018da8e581beb0703c4` |
| Upstream do Manager | main | `49f0b5fa08862bed50af70062a7ebc52005be988` |

As árvores de trabalho estavam limpas antes e depois dos builds. Os forks têm históricos locais independentes. `git merge-base` não retornou ancestral comum nas comparações acima. O histórico efetivo de firmware custom começa em `6078339c`. Use a tag resolvida para comparar árvores com `git diff upstream-tag HEAD` e a raiz do fork para atribuir as mudanças internas.

Origem do pacote testado: [release v1.11.2-br-v2.15](https://github.com/ludufre/sd2snes/releases/tag/v1.11.2-br-v2.15). SHA-256 do ZIP: `7a9e3433c52bd9f69cde2f41bb0d07325400f8dfe928bf1f2b33942b8e2b25f7`. SHA-256 do `fpga_base.bi3` no pacote: `a0ab9d6f549756aeb9a2132d557046066c669fee7166f6b8bca773fa5c0102d7`.

## Binários

| Origem | Arquivo | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| Release e build upstream | menu.bin e m3nu.bin | 131072 | `4dd42fef8715b753608d81f91e5bcf1edaf0ddd608f2c9fae59e41701e9b72e3` |
| Todas as três origens | igmenu.bin | 21285 | `b14dcd9ca7f0cf7a25d9d4abead5b0cd33ba503431ac48acea603f18ad34f66d` |
| Release | firmware.im3 | 186120 | `0b03e8eb4e7af12965d3a89ec2d3371b0c1a877f533761574d2f34e67162112a` |
| Release | firmware.stm | 201588 | `835712f0e4596067c8bdabf28b6b4c910a014e00cb85312ddfce433b0acc95b8` |
| Build upstream | firmware.im3 | 187284 | `e3564f029bbd9c7376048028291cbccd8be2873155653b76f2eef9d55934a30e` |
| Build upstream | firmware.stm | 202816 | `4d0294a16bc71b1d996919650855856752442e3f929daa26864be34c53ba00bb` |
| Build custom Linux | menu.bin e m3nu.bin | 262144 | `28394a36e48e8cc0c9deeb64fc2ddc72b5cd829bc5f09069a3573fcce3380d3b` |
| Build custom Linux | firmware.im3 | 195388 | `19d0646835f6094b5baf2a517dbfb79c4471451ae3804d148828dfe5449a2387` |
| Build custom Linux | firmware.stm | 210948 | `db1586f28b25061d618933914f4743d282cb403c805f6a0703765997b0e89451` |
| Primeiro Stage 8 | menu.bin | 262144 | `87bccc16ad846cd791a47b9bd17a3fa41064c68bafb4c44ce1e976f2643de57a` |
| H1 | m3nu.bin | 262144 | `b894be2dca2da060caec52fa43cf2a9e860ef739729e00374d083d7fb0cd7858` |

`cmp` confirmou identidade do par custom e identidade dos menus da release com os menus upstream reproduzidos. O menu Linux custom diverge do SHA Windows `939f9ad4…54eb` no handoff. Os binários do MCU também têm tamanhos distintos entre release e rebuild da tag. O gerador do cabeçalho usa a hora para o identificador de versão por padrão, o que é uma fonte adicional de diferença entre builds. A imagem exata que falhou fisicamente ainda precisa ser comparada com o binário custom Linux.

## Caminho do arquivo até a CPU

```mermaid
flowchart LR
  SD["SD / m3nu.bin"] --> MCU["MCU / FatFs"]
  MCU --> DMA["FPGA / SD DMA"]
  DMA --> RAM["PSRAM / C00000"]
  RAM --> CPU["Mapper 7 / CPU SNES"]
```

1. `src/config-mk3:32` e `src/config-mk3-stm32:55` definem `/sd2snes/m3nu.bin`. `src/main.c:696` seleciona o core base quando necessário. O mini faz parte do firmware e atende o bootstrap.
2. `src/main.c:755` chama `load_rom(MENU_FILENAME, 0xC00000, 0)`. `src/memory.c:333–454` abre via `file_open → f_open`, lê `FIL.fsize` e chama `smc_id`. A reprodução estática de `smc_headerscore` retornou 19 para o header HiROM em FF B0, zero para as outras cinco posições, para oficial, custom e H1. Offset de copier zero. Load address zero.
3. `src/memory.c:607–633` configura o endereço de destino, reabre o arquivo, faz o seek e transmite via `file_read → f_read`, com offload SD para memória. O limite de `romsize_bytes` dentro do laço só vale para `LOADROM_WITH_COMBO`, flag ausente no boot do menu. O laço termina em EOF ou erro. O caller não checa a contagem de bytes transferidos.
4. `src/{lpc175x,stm32f4xx}/sdnative.c` configura a transferência dos setores via `fpga_sddma`. `src/fpga_spi.c:196–204` escreve três bytes de endereço. `verilog/sd2snes_base/mcu_cmd.v:526` incrementa `ADDR_OUT_BUF`. `verilog/sd2snes_base/main.v:996–997,1029–1031` seleciona o endereço MCU no offload para PSRAM.
5. `src/main.c:759–803` aplica o tema, força máscara `0x3fffff` e mapper 7, inicializa estado e solta RESET. Para os endereços ROM pertinentes, `verilog/sd2snes_base/address.v:247–254` implementa `(SNES_ADDR & 0x3fffff) + 0xC00000`. A fórmula mapeia `00:FFFC → C0:FFFC` e preserva C0–CF. Em menu, a janela normal de escrita da CPU é F0–FF. C8 é escrito pelo MCU e lido pelo SNES.

## Layout e pontos de falha

| Pergunta | Evidência e resposta |
| --- | --- |
| C8–CF acessíveis? | Sim para leitura no decoder base no modo menu. C8–CF são buffers, fora dos 256 KiB do arquivo. |
| Carrega 256 KiB? | O caminho normal pede todos os bytes até EOF. É necessário medir a transferência física para confirmar que todos chegam à PSRAM. |
| Truncamento ou wrap? | Nenhum limite desse tipo no laço, no endereço MCU de 24 bits ou na máscara final. O retorno do boot não distingue short read, de modo que a falha física ainda pode produzir imagem parcial. |
| Sobreposição? | O arquivo cobre C0–C3 e o browser reutiliza C3 para começar a armazenar strings. O C3 do arquivo inteiro é FF. `igmenu_stage` usa C2 só ao iniciar jogo. C9 é cover, CA é compartilhado entre scratch da Library e tiles de GameInfo em fases distintas, CB é tilemap e CC–CF é SFX. Nenhuma sobreposição de dados ativos de boot demonstrada com MCU e menu do mesmo build. |
| Leitura acima de 128 KiB antes da tela? | Antes da primeira listagem, `filesel_init → filesel_request_filelist → draw_loading_window → hiprint → resolve_str` lê a tabela `C2:C944` e a string inglesa `C2:A562`. A primeira barra de status usa a tabela `C2:C5F0`. `screen_on` precede a inicialização do seletor. |
| Vetores, tabelas ou ponteiros mudaram? | Vetores da região FFE4–FFFF idênticos, reset em FF06 com JML para C0:014F. O ponteiro de rotina BRAM em FF00 muda de B0D9 para AE1D por relocação. A tabela de menus foi para C1, o pool multilíngue foi de C1 para C2, e ROOT_DIR passou de C2 para C8. |
| Violação LoROM/HiROM? | O campo de mapeamento continua 31 (HiROM FastROM). A seleção de header do MCU permanece HiROM. O tamanho declarado vai de 07 para 08. O mapper 7 imposto depois da carga é próprio do menu. |

No oficial, bytes diferentes de FF aparecem em C0:0000–FFFE (63339 bytes) e C1:0000–F90A (63590). No custom, C0:0000–FFFE (63401), C1:0000–FFFF (65249), C2:0000–CB23 (51998) e C3 (zero). As contagens descrevem o dump e incluem bytes de preenchimento diferentes de FF. O `link.log` coloca `menudata.o65` em C1, `const_lang_str.o65` em C2, termina a região ligada em C2:CB23 e grava uma imagem de 256 KiB.

### Diferença de ABI confirmada

O comando READDIR repassa a área de ponteiros recebida do menu a `scan_dir`. Com **menu oficial + MCU Stage 8**, a tabela comum pode continuar em C2 porque o menu envia C2, mas o ramo de ordenação de `src/filetypes.c:141` usa `SRAM_DIR_ADDR` (C8) em vez de `base_addr`. Abrir uma ROM nesse cruzamento não valida a ordenação. Com **menu Stage 8 + MCU oficial**, o upstream calcula a área de strings como `base_addr + 0x10000`, que vira C9 para a tabela pedida em C8. C9 já excede o teto C8 do upstream, portanto o scan termina ao encontrar a primeira entrada válida. Isso justifica verificar o MCU efetivamente em execução ao interpretar testes cruzados. Essa incompatibilidade explica uma listagem vazia no cruzamento inverso. A tela preta com o par custom continua sem diagnóstico fechado.

## Histórico e reprodução

- `212c40e2` altera `MENU_SIZE` para 262144, declara ROM size 08, separa tabelas C1 e pool C2 e coordena o novo mapa de staging no MCU e SNES. Produziu menu de 262144 bytes.
- `d15cd08c` corrige o fluxo de branches do seletor e `0fc551d7` ajusta metadados e GCC 10. `333d3ea0` só altera `.gitignore`.
- `6078339c` falha na montagem de `filesel.a65` com snescom 1.8.1.1. Exemplos: `stx @print_src`, `stz @print_pal` e `lda #^text_statusbar_library` em contexto de largura inválida. Sem um binário anterior executável e sem resultado físico de `212c40e2`, um bisect de boot não pode marcar esses commits como good ou bad.

Ambiente: Debian 13, snescom/sneslink 1.8.1.1 compilados das fontes da Bisqwit, GNU Arm 10.3-2021.10 e GNU awk 5.4.0. O awk padrão do host era mawk e não reconheceu as expressões GNU de `conf2h.awk`.

Para repetir em clones limpos:

1. Compile host tools com `make -C utils` e `gcc src/utils/genhdr.c -o src/utils/genhdr`.
2. No fork custom, restaure localmente `src/crc.S`, `src/lpc175x/startup.S` e `src/stm32f4xx/startup.S` da tag upstream. São dependências do build MCU ausentes no snapshot versionado do fork. Para gerar os mapas no Linux, dê permissão de execução a `snes/utils/mkmap.sh`. A tag upstream já possui as fontes necessárias.
3. Extraia 56944 bytes a partir de 0x1E52C do IM3 oficial e do offset 0x1E88C do STM oficial. Confirme que os dois recortes são iguais e têm SHA-256 `da699661ecdbb506faba84533ccc96c2d6db8aac2a51381a81128b9af8362787`. Use o recorte como `verilog/sd2snes_mini/fpga_mini.bi3`.
4. Execute `make -C snes -j1` para evitar disputa dos dois links pelo `link.log`. Gere `src/.ARG_VERSION` com `1.11.2-br-2.15` quando precisar repetir o mesmo versionamento. Crie `src/obj-mk3` e `src/obj-mk3-stm32` antes dos builds para contornar a dependência de diretório sem barra.
5. Execute `make -C src CONFIG=config-mk3` e `make -C src CONFIG=config-mk3-stm32` com GNU awk e GNU Arm no PATH. Compare com `wc -c`, `sha256sum` e `cmp`. Os três arquivos .S e a alteração de permissão foram retirados da árvore de trabalho ao fim. Nenhum commit.

Testes concluídos: identidade binária com `cmp`, inspeção de cabeçalhos/vetores/padding, resolução de ponteiros multilíngues a partir do binário, validação da fórmula do mapper em pontos de fronteira, dois testes i18n e suites host (15 IPS/BPS, 28 buckets, 96 NES CHR, 20 patch match e 16 patch naming). Os testes host foram repetidos com `ASAN_OPTIONS=detect_leaks=0` porque LeakSanitizer não funciona sob o ptrace desta sessão. FPGA analisado pelo RTL do core base, sem recompilar Quartus ou comparar seu bitstream com uma síntese local.

## Próxima missão

Rodar H1 com os firmwares custom que já iniciaram com o menu oficial e trocar somente `/sd2snes/m3nu.bin`. H1 preserva os primeiros 131072 bytes oficiais e acrescenta exatamente 131072 bytes FF, sem recalcular o cabeçalho. Se iniciar, instrumentar a leitura de C2 e o primeiro READDIR do custom e confirmar a identidade dos binários realmente testados. Se H1 reproduzir a tela preta e o controle oficial voltar a iniciar, instrumentar a contagem e o readback de PSRAM em C0, C1, C2 e C3. Uma correção de boot depende dessa distinção.
