# WORK-R19 — display local e admissão isolada

**Execução entregue. G2 continua BLOCKED para admissão e hardware.** O opt-in padrão conserva entrada travada e `I1_MANIFEST_APPROVED=0`. O código de renderização local foi montado, linkado e executado em um harness de instruções 65816. O caminho ARM ativo foi compilado separadamente com inibição de publicação.

## Integração

Reconstituí a árvore R18 `42851bc26859f08b412f3a74c2461dcc0d90d562` sobre upstream `3f61965fcf2ba3dd934c91750264dbacec7ab8fd`. Conferi as fontes FW-R20, UI-R21 e o parecer UQ-R19. A UI-R21 aplicou nos três arquivos de implementação. O hunk com posição incompatível no Makefile foi reaplicado à regra real de geração. O assembler recusou o comentário isolado do include com flag 1. Troquei-o por um include vazio. O patch final passou em `git apply --check` e reproduziu a árvore `a71a6c51d829b690401fde8e0c231e628028bf69` em worktree limpa. [Patch](../../evidence/WORK-R19/integration.patch) · [Verificação da árvore](../../evidence/WORK-R19/replay.log)

`fileman_bank` conserva o fluxo nativo e o ACK. Para o owner I1, o restage só é registrado após abertura válida, tamanho exatamente `0x70000`, seek a `0x30000`, stream completo e posição final esperada, fechamento sem erro e reset ausente. O stream confere cada leitura FatFs. O CRC posterior das faixas confere o conteúdo em PSRAM. O latch é revogado por novo restage, comando nativo interveniente fora de SysInfo, troca de mapper ou reset.

SysInfo para o fetcher SFX e pausa o DAC imediatamente antes da prova. O estado do fetcher é lido por F7 bit 1. O owner recusa estados MCU de música, SFX, rádio, módulo, GameInfo CRC e offload. F1 bit 15 é atividade SD-DMA. Bit 14 é fase do cursor do DAC, portanto o valor desse bit independe da prova de parada. A quiescência SD exige ausência de offload e fecha leitura nativa com CMD12 e DAT0 quando necessário. São condições verificadas por código e RTL, com execução simulada dos pontos de decisão.

Antes de verificar e publicar SI2, `i1_offline` inibe os efeitos nativos do SysTick e preserva os ticks. O caminho positivo permanece dentro do loop selado, sem passar por USB, Link, menu principal, módulo, cover ou CRC. A saída apaga o marcador, valida a transição esperada, limpa MCU_CMD antes de sinalizar RDY e só entrega o controle a HELLO. Comando estranho, reset ou publicação interrompida após PREPARED levam ao terminal. A recusa antes de PREPARED restaura os serviços nativos. O owner consome o armamento antes da revalidação. [Harness C e resultados](../../evidence/WORK-R19/owner.log)

## Faixas ligadas e escritores

| Faixa sandbox, fim exclusivo | Conteúdo | CRC32 |
| --- | --- | --- |
| C0FC36–C0FE19 | Dados, preparação, identidade e terminal residentes | 4534B603 |
| C19F24–C19F28 | JML de Memtest | E4126A8A |
| C1C2A1–C1C2B8 | Entrada de 23 bytes da tabela nativa | 0A9FCD85 |
| C56616–C57885 | Cliente, transporte, validador, display e fonte | 20E9D54A |

O harness limita fetches e leituras ROM às faixas acima e só permite C5 após prova SI2 no MCU simulado. Conferi 274 alvos explícitos do cliente e 20 do residente contra símbolos ligados. Extraí os destinos máximos de tema da tabela `_GFXPTR_` real, incluindo font e gradiente GI. Todos ficaram fora das faixas. O viewer ainda pode sobrescrever C5 em operação nativa e o restage continua obrigatório. Cover/GameInfo usam C9–CB e SFX CC–CF. Boot, handoff, recarga nativa e programação do mapper são fronteiras do tempo de vida. O CRC em SysInfo é posterior à primeira execução de C0/C1. A exclusão dos destinos conhecidos de tema e do viewer não valida por si só a proveniência do código pre-entry em PSRAM. [Auditoria de escritores e alvos](../../evidence/WORK-R19/writers.log) · [Manifesto candidato, bloqueado](../../evidence/WORK-R19/i1_manifest.candidate.h)

## Execução ligada

- **Opt-in travado:** entrada C1 → C0 → terminal vermelho, com zero acessos ao mailbox e zero fetches em C5.
- **Sandbox:** recusou cover pendente, mailbox ocupado, capacidade FM ausente, restage incompleto ou sem ACK, marcador anterior sem publicação nova, identidade errada, flag SI2 ocupada e token incorreto. Os testes de ausência permanente de ACK e SI2 avançam os contadores até a última iteração e exercitam a saída real. O timeout VBlank executou as 65.537 leituras do ramo testado e manteve forced blank.
- **Transporte e display:** o MCU roteirizado recebeu FM, SysInfo, saída RDY e 107 quadros I1, encerrando em FENCE. Nenhum acesso a CMD, PARAM ou RDY ocorreu depois de FENCE. O sink checou upload exato da fonte 2bpp de 1.536 bytes em forced blank e a projeção com padding. Mostrou Alfa, Aurora, Beta, Cafe, 612 bytes e CRC de linhas `4DBB7A54`. A pilha mínima observada nesse percurso foi `1FF6`, 9 bytes abaixo do SP local inicial. Isso mede somente o percurso simulado.
- **Preservação:** 489 símbolos WRAM preservados, clears A8 de `7E0F3E`, vetores preservados salvo checksum, tails EXT1/C4 preservadas e `igmenu.bin` idêntico. Os verificadores de bancos, cabeçalho e hook passaram. O menu opt-out e o corpo intermediário STM32 opt-out são idênticos ao controle R18.

[Log do 65816 e hashes SNES](../../evidence/WORK-R19/linked.log) · [Harness](../../evidence/WORK-R19/linked-local.py)

## Medições

| Variante | C0/C1/C5 livres | Flash STM32 | RAM estática | Overlay 1 antes do FIL |
| --- | ---: | ---: | ---: | ---: |
| Opt-out | 726 / 291 / 39.403 B | 164.260 B | 29.452 B | 92 B |
| Opt-in travado | 228 / 289 / 34.684 B | 149.494 B | 32.726 B | 84 B |
| Sandbox sem admissão | 231 / 289 / 34.684 B | 163.027 B | 32.738 B | 84 B |

O ELF de medição inclui as rotinas ARM ativas, mas um byte `volatile const` inicializado em 1 desvia antes de PREPARED mesmo após prova. O manifesto versionado continua em 0. Os frames estáticos LTO incluem 120 B para `main`, 136 B para `library_i1_enter`, 104 B para `verify` e 648 B para `i1_storage_stat`. São frames individuais, não um máximo combinado de stack em hardware. Os verificadores de overlay e alcance de IRQ passaram. [Opt-out](../../evidence/WORK-R19/build-out.log) · [Travado](../../evidence/WORK-R19/build-locked.log) · [Sandbox](../../evidence/WORK-R19/build-sandbox.log) · [Stack e símbolos ARM](../../evidence/WORK-R19/active-sizing.log)

## Reprodução e pendências

1. Em três worktrees na árvore R18, aplique `integration.patch`. Com snescom/sneslink 1.8.1.1, rode `make -C snes -j1 menu.bin m3nu.bin igmenu.bin map` sem flags, com `LIBRARY_I1=1` e com `LIBRARY_I1=1 I1_SANDBOX_ENTRY=1`.
2. Rode `linked-local.py <snes-sandbox> <snes-travado> <snes-opt-out> <docs/coordination/evidence> <coverage.json>`, depois `writer-audit.py <raiz-sandbox> <coverage.json>` e `owner-restage.py <raiz-travado>`.
3. Para STM32, use Arm GNU 13.3.Rel1 e GNU awk. Reaproveite a mini FPGA do procedimento [WORK-R03](WORK-R03.md). Rode `make -C utils`, `make -C src/utils` e `make -C src CONFIG=config-mk3-stm32 -o obj-mk3-stm32/cfgware.h -j7`, com ou sem `LIBRARY_I1=1`. No sandbox de medição isolado, use as faixas candidatas, compile o código do manifesto ativo e mantenha a inibição documentada em `sizing-only.patch`.

O harness executa opcodes do menu com um MCU roteirizado e um sink de PPU. Falta fechar proveniência do residente antes de executar C0/C1 e validar os caminhos de escritores indiretos e a transição real de ownership em conjunto. O timing físico de IRQ/SD/DAC, a saída de vídeo e a recuperação de boot P0 permanecem pendentes. O replay congelado de FAT/wire foi preservado. Nenhum binário ou pacote físico foi publicado.
