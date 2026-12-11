# WORK-R14 — D24 e configuração de features FPGA

**Candidato D24B8-06 compilado, verificado e disponível para revisão COORD.** B2 de D24 depende de autorização separada. D21 continua STOP físico, Golden/TEN ficaram NOT RUN no D21 e G2 segue aberto.

## Evidência e correção

Base isolada em upstream 3f61965fcf2ba3dd934c91750264dbacec7ab8fd, coordenação 9b08fb7592e0d8065e0f02ba19b556bd08ca73bb. Reapliquei a série WORK-R11/R12/R13 até D21 e o patch FW-R15 real, todos com git apply --check. O relatório FW-R15 continuava ausente no snapshot, e a análise usou o patch e fonte efetivo. Li UI-R15, preservei seu P0 separadamente, sem compilar ou ativar a variante. O diff D24 sobre D21 passou em git diff --check e git apply --reverse --check.

D21 chamava fpga_set_features(0). A RTL usa featurebits[10:7] como teto e, com teto zero, força brilho zero para escrita de INIDISP com brilho maior. Isso é compatível com a TV reportada com sinal preto, mas não demonstra causa física única ou qual MCU estava efetivamente ativo. O proprietário reportou rollback oficial funcional em boot, browser, cover, Mega Man X e retorno por hotkey. A versão do MCU pós-rollback não foi confirmada via SysInfo. [Resultado físico registrado](../../evidence/WORK-R13/B2-2026-12-11.md).

D24 usa FEAT_CMD_UNLOCK | FEAT_2100_LIMIT_NONE, os mesmos dois bits/campos obrigatórios de src/memory.c:1785 no preload nativo. O ELF em 08012922 passa 07A0 em r0, com BL ao setter em 08012926, depois do mapper e antes de liberar reset em 080129C8. Em fpga_set_features o ELF lê CFG + 0x144 e altera somente bit 13, depois chama fpga_cmd16 com opcode ED. CFG está em BSS zerada no startup e o caminho D2 é anterior a cfg_load. Assim a escrita esperada no cold boot é ED 07 A0 (teto 15, unlock bit 5, sem MSU/DMA1/outras features opcionais). O spy extraiu os corpos reais de fpga_set_features e fpga_cmd16 e capturou esses três bytes, além do caso contrafactual CFG.bus_compat=1, ED 27 A0. RTL mcu_cmd.v:587 junta high/low; main.v:1268–1271 e 1862–1868 implementam o teto. main.v:1317/1421/1460 usa unlock em OR com gates existentes. Não concluo que o mailbox estivesse necessariamente inacessível no D21 nem que SPI, mapper ou brilho D24 já foram medidos fisicamente.

[Patch D24](../../evidence/WORK-R14/d24-from-d21.patch) · [ELF e pilha](../../evidence/WORK-R14/mcu-map-and-features.log) · [Spy](../../evidence/WORK-R14/feature-spy.log)

## Validação

- Build limpo SNES → digest real CA7A852C → STM32, com snescom/sneslink 1.8.1.1, Arm GNU 13.3.Rel1 e GNU awk 5.3.2. Usei a mini FPGA do ZIP oficial por extract-cfgware.py de R03, sem síntese. Passaram checks de banco, header, hooks, módulos, overlays e alcance.
- menu.bin e m3nu.bin idênticos. Comparação contra m3nu D21 arquivado encontrou somente quatro bytes diferentes, em offsets FFDC, FFDE (checksum) e 056622, 056627 (ID). Isso preserva rotina terminal, init clássico e wrapper NMI sem MSU. Verificador ligado D24 passou para 146 + 212 tabelas, CRCs, 489 símbolos WRAM, append 111 B, tails EXT1 e terminal BRA self. Selftest de CRC ligado executado no harness de subconjunto 65816, D20 FAIL de controle, D24 chega a d1_next. Harness não simula PPU/FPGA ou console completo.
- Build SNES normal separado produziu menu.bin, m3nu.bin e igmenu.bin idênticos à baseline upstream. STM32 normal não recompilado nesta rodada. A única fonte C alterada é compilada apenas com BRAM8_DIAG e o respectivo digest também é exclusivo. Core congelado byte a byte. Guards de USB/reset/FENCE e fluxo de boot mantidos.
- STM32 flash 152.057 B, RAM 27.258 B. Frames estáticos boot 72 B, gate 16 B, CRC 88 B, SysTick 8 B, TIM2 0 B. Sem novo bound transitivo global. ovl1 conserva 92 B até FIL. Verificados 5 overlays pareados com build 645A7A0A e CRCs internos. [Build STM32](../../evidence/WORK-R14/stm32.log) · [Mapa SNES](../../evidence/WORK-R14/menu-link.log) · [Checks](../../evidence/WORK-R14/build-checks.log) · [Binário ligado](../../evidence/WORK-R14/linked-tests.log) · [Selftest](../../evidence/WORK-R14/selftest.log).

## Entrega para revisão

| Arquivo | Bytes | SHA-256 |
| --- | ---: | --- |
| menu.bin e m3nu.bin | 458.752 cada | d77099f13881620d5e2ee92bd6065c3f439730f6b91c60dec893f975708c6398 |
| firmware.stm | 152.724 | f991af3d2bf93c259923d2c67c9f6ba6a367e999f5b65d8dacc8327338152ecc |
| ZIP de revisão | 599.313 | a94bd9fe8468b445d106ac1fd20a1d0dc51f9871b519fd9bb0c54381c32ec3d2 |

[WORK-R14-D24B8-06-COORD-REVIEW-ONLY.zip](https://chatgpt.com/library?file_id=libfile_8c3cc04dc69c8191bb73827e0c893ab4&account_id=personal). Revisão 1 corrige apenas o ID no roteiro interno, com os 18 payloads iguais à revisão inicial. Validei reabertura, nomes, CRC ZIP, tamanhos e SHA-256 de todos os payloads. É overlay pareado, para a release oficial intacta. Nenhuma FPGA ou intermediário no ZIP. D21, R03, produção, cartão e INBOX preservados.

[Manifesto](../../evidence/WORK-R14/MANIFEST.tsv) · [Pré-requisitos FPGA/release](../../evidence/WORK-R14/prerequisite-verified.tsv) · [Empacotamento](../../evidence/WORK-R14/archive.log) · [Roteiro e rollback](../../evidence/WORK-R14/REVIEW-ONLY.md)

## Próximo ensaio após B2

Primeiro observar o prompt e confirmar ID D24B8-06 em cold boot no STM32 de controle, com cartão secundário sem saves e USB/Link desconectados. Golden A primeiro (145 replies, 146 enviados, 786 bytes lógicos, 042DCA50/CLOSE 04D41117), depois TEN X em cold boot separado somente se Golden conforme (211/212/1498, B753169D/CLOSE 215A7A76). FENCE SENT é local. Sem reset/hotplug. Desligar em recusa, travamento ou conclusão e restaurar o conjunto oficial inteiro. Se D24 ainda ficar preto, P0 permanece fallback separado mediante autorização. Nenhum teste físico D24 executado.
