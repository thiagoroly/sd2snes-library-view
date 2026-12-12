# WORK-R18 — integração residente I1

**Estado proposto: BLOCKED para admissão.** A integração, os builds, os mapas e os testes isolados estão disponíveis. A seleção experimental termina em C0 e o manifesto continua com `I1_MANIFEST_APPROVED=0`. P0 continua sendo o boot do FXPAK Pro.

## Entrega

Reconstruí o upstream `3f61965fcf2ba3dd934c91750264dbacec7ab8fd` com a pilha WORK-R17, árvore Git `999f39bb52dfafdf1580128053035513f952cd46`. O patch FW-R19 aplicou com `git apply --check`; integrei também os arquivos owner do FW-R19. Apliquei os dois arquivos novos de UI-R20 diretamente e rebati os quatro hunks rejeitados sobre as fontes reais de R17, incluindo a continuação do cliente C5. O patch final, reaplicado em worktree independente, produz a árvore `42851bc26859f08b412f3a74c2461dcc0d90d562`. Os textos da entrada passaram de C1 para C0 para manter o piso de 256 bytes livres em C1. [Patch incremental](../../evidence/WORK-R18/integration.patch)

## Entrada e prova de alcance

| Fase | Evidência ligada | Dependência e limite |
| --- | --- | --- |
| Seleção | `show_memtest → C0FC5F → C0FE39 → C0FE64` | O salto incondicional para o terminal ocorre antes de acesso ao mailbox, ao candidato em C0FC70 ou a C5. |
| Preparação C0/C1 | `ovl_call_genfonts C0AFB7 → genfonts C00698`; fonte DMA `font C10000` e `zero C00EE3` | Código residente no mapa. A fonte da font pode ser aplicada por tema em runtime (`src/theme.c`). |
| HDMA/NMI | `bgx_call_shdma C04BEE → setup_hdma C04B5A → bgx_hdma_gate C1FD61` | Flag A8 ativa seleciona mask `3F` e evita `fm_bank_ok → bgx_setup` no ramo HDMA. Espera blank, habilita HDMA e então `$4200=$81`. `NMI_ROUTINE C00000` usa DMA dos tilemaps WRAM com BGX/CJK/mouse desativados. `IRQ_ROUTINE C0019A` reconhece `$4211`; no candidato o IRQ fica mascarado e o estado BGX é limpo. O wrapper NMI mantém o store de 8 bits em `$2006` fora do modo I1 e suprime-o durante I1. Timing e estado herdado de VRAM/WRAM permanecem sem prova em emulação. |
| Restage | `FM_OP_BANK` antes de `CMD_SYSINFO` | `fileman_bank` lê do offset `0x30000`, limita a `0x70000` e desarma antes de tocar PSRAM. Seu retorno regular fornece ACK mesmo em falha de leitura. Para C5, o ACK e magics sozinhos são insuficientes. |
| Admissão | dupla amostra SI2 com ID exata, flag mask `83`, limpa/readback do precursor, aguarda MCU=0/SNES=55 antes de `JML C566A4` | O fluxo candidato envia somente o restage e SysInfo antes de C5. Primeiro comando após a saída seria HELLO `5B`. |
| Transporte e UI | cliente C5, `ui_call_wopen C0A614`, `gi_call_hiprint C07F81`, `cjk_window_edge C191CD`, `win_rowbytes C19191` | O caminho de janela e texto usa WRAM e ramos de resolução de strings/idioma. O fluxo terminal usa helpers locais após FENCE. Os testes do cliente substituem a impressão final por captura, então a ausência de comandos de todos os caminhos assíncronos e dependências transitivas ainda carece de prova. |

As envoltórias medidas do binário final são C0/C1 para início, vetores, helpers e dados DMA, e C5 para o cliente, strings e validação. [CRCs e verificação dos bytes ligados](../../evidence/WORK-R18/linked-gate.log) · [Mapa residente](../../evidence/WORK-R18/i1-resident.map) · [Mapa cliente](../../evidence/WORK-R18/i1-client.map)

Um CRC dos bancos inteiros não serve como faixa imutável. `theme.c` pode escrever fonte, paleta e outros recursos nos três primeiros bancos. C5 pode ser sobrescrito pelo viewer e exige restage verificável. O modo candidato reutiliza tilemaps e tabelas de HDMA em WRAM, e o teste isolado não cobre o ciclo de renderização nativo. Assim, o inventário é uma envoltória para revisão. O gerador do FW-R19 valida SHA, ordenação, sobreposição e inclusão de símbolos, mas ainda falta um fechamento dos intervalos imutáveis com dependências e tempo de vida comprovados. Nenhum manifesto aprovável foi gerado.

## Armamento de uso único

A proposta recebida apagava PREPARED e reescrevia SI2 em toda iteração, inclusive se o SNES já tivesse lido a publicação anterior. O loop integrado mantém uma publicação positiva estável até a saída de SysInfo. A publicação escreve o identificador entre invalidar e restaurar o primeiro byte do marcador. Se o comando ou reset mudar antes do marcador final, o preparo é revogado. O owner só arma ao sair com comando RDY e condição quiet válida. A primeira tentativa de `5B` consome o armamento antes de validar novamente a geração, o CRC e o domínio SD. Sem publicação positiva há refresh nativo normal. Um teste host do C real com mailbox e memória sintéticos cobre polls repetidos, consumo duplo, geração/cookie, saída errada, mudança durante a escrita do ID, reset, restage/mapper, checksum/overlap e estados ocupados. Não mede latência do barramento e não prova atomicidade física da publicação. [Teste](../../evidence/WORK-R18/owner-test.py) · [Log](../../evidence/WORK-R18/owner.log)

`fpga_status()` lê GETSTATUS (`F1`) com o primeiro byte em bits 15–8. No RTL base, `mcu_cmd.v` concatena `SD_DMA_STATUSr`, `DAC_STATUSr` e o estado MSU. Bit 15 acompanha atividade SD-DMA até DONE (`sd_dma.v`). Bit 14 é o bit 8 do endereço de leitura do DAC (`dac.v`), portanto o teste `C000` é conservador e sujeito a recusa por fase de leitura. Zero nesse bit não demonstra DAC inativo. O domínio do áudio também é verificado com os estados MCU de música e SFX. O STM32 opt-in desabilita IRQ USB, mantém reset e clock USB desligado e confere enable e pending. O SD nativo usa GPIO e o offload é do FPGA. `i1_sd_quiesce` rejeita flags parciais e estado de gravação, e no estado de leitura exige resposta CMD12 e DAT0 liberado por espera limitada. Esses caminhos e as checagens de IRQ do linker foram inspecionados. Uma amostra de RTL e flags não demonstra ausência de operação concorrente no hardware.

## Build e verificações

| Build | Resultado |
| --- | --- |
| SNES opt-in | menu/m3nu iguais, 458.752 B. C0 livre 132 B, C1 289 B, C5 36.528 B. 489 símbolos WRAM nativos preservados. Os dois clears de `7E0F3E` são A8. Header e vetores preservados salvo checksum regenerado. Tails EXT1 e C4 preservadas. |
| SNES opt-out | Mesmo menu do rebuild upstream de controle. `igmenu.bin` igual nos dois modos. Verificadores de banco, header e hook passaram. |
| STM32 opt-in, manifesto 0 | Flash 149.415 B, RAM estática 32.722 B. Overlay 1 com 84 B antes do FIL no mapa. Link e verificadores de overlays/IRQ passaram. |
| STM32 opt-out | Flash 164.260 B, RAM estática 29.452 B. Corpo intermediário igual ao controle. O firmware empacotado difere no cabeçalho gerado. |
| 65816 cliente ligado | 4 linhas, 612 B, CRC `4DBB7A54`; validação de identidade exata via nonce/token/ticket, estados CONTROL, CLOSE, casos inválidos e projeção ASCII passaram no harness isolado. |
| Owner/sysloop ativo no host | `APPROVED=1` existe apenas no mock host com duas faixas sintéticas e checksum simulado. O ELF STM32 com caminho de admissão habilitado e a margem de stack durante admissão permanecem sem medição. |

[Build e hashes](../../evidence/WORK-R18/build.log) · [ARM opt-in](../../evidence/WORK-R18/arm-opt-in.log) · [ARM opt-out](../../evidence/WORK-R18/arm-opt-out.log) · [65816](../../evidence/WORK-R18/linked-client.log)

## Reprodução

Parta da árvore R17 acima, aplique `integration.patch` em duas worktrees e faça `make -C snes -j1 menu.bin m3nu.bin igmenu.bin map` com `LIBRARY_I1=1` em uma e sem essa opção na outra. Use snescom/sneslink 1.8.1.1 e Arm GNU 13.3.Rel1. Prepare a mini FPGA como em [WORK-R03](WORK-R03.md) e execute `make -C src CONFIG=config-mk3-stm32 -o obj-mk3-stm32/cfgware.h -j6` nos dois modos. Rode os scripts `linked-gate.py <snes-opt-in> <snes-opt-out>` e `owner-test.py <raiz-do-firmware-opt-in>`. Para revalidar o cliente alterado, reutilize `WORK-R17/linked-65816.py <snes-opt-in> <docs/coordination/evidence>`. O FAT e CRC canônicos do R17 foram preservados no diff e o replay FAT não foi repetido.

## Próxima verificação

Fechar um conjunto mínimo de preparação e renderização residente que reconstrua o estado clássico de VRAM/WRAM de forma determinística, e auditar dependências transitivas e escritores das faixas após restage. Em seguida medir o caminho ligado com traço do mailbox e interrupções antes de considerar manifesto 1. Hardware, pacote físico, migração e FPGA novo permanecem fora desta entrega.
