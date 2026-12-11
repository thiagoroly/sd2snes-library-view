# WORK-R13 — Correções P0 e candidato D21

**D21B8-05 compilado, verificado e entregue para revisão COORD.** D20B8-04 continua STOP físico. O D21 exige B2 explícita antes de instalação. G1 básico preservado e G2 aberto.

## Correções

Reconstituí D20 em checkout isolado do upstream 3f61965fcf2ba3dd934c91750264dbacec7ab8fd, aplicando a pilha documentada em WORK-R11 e depois WORK-R12/d20-from-d19.patch. Coordenação observada em 944f8903727363212a659d2fe9e7ffb48e8850b2. O patch D21 aplica sobre D20 e passou em diff --check e reverse apply --check. D20 arquivado mantém SHA-256 original.

1. Restaurei CMP #$C6D9 para o low16 do CRC bruto e confirmei o high16 $340B. Na auditoria da mudança D19, as outras trocas C6→C5 são a página de link, o banco fonte de impressão e operandos longos indexados de tabela. No fixture TEN, a alteração C5→C6 do byte de sequência corrige o WRITE final, conforme verificação WORK-R11. Não houve outra troca de constante indevida nesse diff.
2. BRAM8_DIAG agora gera e seleciona d2_dma.o65. O primeiro link acusou BGX_ON indefinido. Incluir memmap.i65 no arquivo gerado resolveu o símbolo. O caminho ligado grava BGX_ON=0, carrega máscara 3F, espera VBlank, ativa HDMA 0–5 e escreve 81 em 4200 para NMI/autojoy. Ele não chama bgx_hdma_gate nem pode seguir desse ponto a fm_bank_ok, independentemente de FM_CLIPINFO residual. O startup ligado configura brilho 0F em 2100 antes de setup_hdma. IRQ de temporização permanece desabilitada pelo valor 81, e o wrapper NMI continua sem escrita em 2006. O Makefile normal conserva dma.o65 e header.ips.

[Patch D21](../../evidence/WORK-R13/d21-from-d20.patch) · [Falha inicial de link](../../evidence/WORK-R13/first-link.log) · [Mapa final](../../evidence/WORK-R13/menu-link.log)

## Testes e artefatos

| Verificação | Resultado |
| --- | --- |
| Autoteste do CRC | Harness executa a rotina ligada com subconjunto de opcodes 65816 e entrada A8/X16, DBR 7E, DP 0. D20 real compara C6D9 contra C5D9 em C568C4 e alcança FAIL. D21 compara C6D9 contra C6D9, depois 340B contra 340B em C568CC, e alcança d1_next em C56A22. CRC bruto calculado independentemente com zlib é 340BC6D9. |
| Link SNES | BANKCHECK, HDRCHECK e HOOKCHECK passaram. As 358 linhas Golden/TEN e CRCs conferem com fixtures. 489 símbolos WRAM preservados e append de 111 B. Os dois tails EXT1 conferem com o controle reconstruído. C5 livre 26.936 B, C6 livre 9.477 B. |
| STM32 | Recompilado a partir do CRC real 91146AA6 com Arm GNU 13.3.Rel1, mesma mini FPGA oficial. FLASH 152.053 B, RAM 27.258 B. Cinco overlays build 38AC04B4 passaram verificação de ID, tamanho e CRC interno. ovl1 conserva margem de 92 B. Frames estáticos permanecem boot 72 B, gate 16 B, CRC 88 B, SysTick 8 B e TIM2 0 B. |
| Normal | Build do menu normal em checkout separado, option off. menu, m3nu e igmenu idênticos ao controle upstream. A mudança STM32 limita-se à identidade e ao digest do arquivo diagnóstico, ausente do build normal. |
| Isolamento | Reset, SI2, offline USB, FENCE e renderer terminal foram preservados como D20. O Core C congelado confere byte a byte, sem replay redundante. O teste 65816 não simula PPU, IRQ, FPGA, MCU ou o console completo. |

[Execução isolada do autoteste](../../evidence/WORK-R13/selftest.log) · [Inspeção do binário ligado](../../evidence/WORK-R13/linked-tests.log) · [Build STM32](../../evidence/WORK-R13/stm32.log) · [Checks e guarda normal](../../evidence/WORK-R13/build-checks.log)

menu.bin e m3nu.bin têm 458.752 bytes, são idênticos, SHA-256 c017d8f94a2daa488a9e28109f256621762a3eb5570744238841fcaf8dc909e4. firmware.stm tem 152.720 bytes e SHA-256 7efdf41c04245f21035c0098b11cf56a46bdeba1f6ef49669d477cf0aef7655e.

[WORK-R13-D21B8-05-COORD-REVIEW-ONLY.zip](https://chatgpt.com/library?file_id=libfile_ccaadfbbeb2481919578ada312ca74f3&account_id=personal) · 599.294 bytes · SHA-256 af34c15c3e396f6d75c099131fe843a260962911380eefd027cb7a58cc6f3b15. Overlay de 18 payloads para a release oficial intacta. Reabri o ZIP e conferi conteúdo, tamanhos e SHA-256 de todos os payloads. A FPGA base oficial é pré-requisito verificado e permanece fora do ZIP. Nenhuma alteração em FPGA, controle R03, D20, INBOX ou produção.

[Manifesto e pré-requisitos](../../evidence/WORK-R13) · [Roteiro e rollback](../../evidence/WORK-R13/REVIEW-ONLY.md)

## Pendências físicas e próximo ensaio

Não resta bloqueador conhecido nas duas correções de C21. Não medi condição elétrica de reset, watchdog option bytes, mapper por readback independente, latência CRC, limite global transitivo de stack ou recepção FENCE. B2 continua decisão separada da coordenação.

Após B2 explícita, boot frio no G1 STM32 60 Hz, cartão secundário sem saves e USB/Link desconectados. Golden primeiro, A, 145 replies / 146 enviados / 786 bytes lógicos, CRC 042DCA50 e CLOSE 04D41117. Somente após Golden conforme, outro boot frio para TEN, X, 211 / 212 / 1.498, CRC B753169D e CLOSE 215A7A76. FENCE SENT indica emissão local. Desligar em recusa, travamento ou fim. Sem reset/hotplug/concorrência. Restaurar o conjunto de controle inteiro e verificar MCU efetivamente ativo, browser, SysInfo, ROM e retorno.
