# WORK-R16 — Cliente 65816 I1 ligado com admissão desabilitada

**Build SNES e STM32 de bancada passou. I1 permanece inelegível para admissão nativa.** G1/B2 D24 restritos preservados e G2 aberto.

## Integração

Baseline upstream 3f61965fcf2ba3dd934c91750264dbacec7ab8fd. Coordenação observada 57586578650b881d249fab7939afa7b7f4567f0d. Reapliquei FW-R17 e o bridge WORK-R15 no checkout isolado e usei o arquivo real UI-R18/i1-client.a65. O relatório UI-R18 estava ausente no snapshot. Preservei os PASS e fixtures R15. I1_MANIFEST_APPROVED ficou 0 em todo o ciclo.

O patch adiciona variante opt-in LIBRARY_I1, append de scratch WRAM, título ausente e limite de limpeza carregado por dois símbolos relocados. A escrita de i1_chunk agora é byte, sem tocar o vizinho. Antes de emitir FENCE, o cliente relê CMD0/RDY55. Removi a composição BGX do renderer antes de CLOSE e dos caminhos terminais, que ficam em hiprint local e spin. Tabelas, vetores, startup e SysInfo normais foram preservados. A entrada C5 permanece **sem caller nativo**. Memtest permanece nativo e nenhum restage experimental foi ligado. Isso evita saltar para o banco emprestável sem prova. O renderer de bancada pressupõe apresentação clássica, cuja seleção segura antes de admissão continua pendente.

[Patch](../../evidence/WORK-R16/ui-link-from-r18.patch) · [Mapa de link](../../evidence/WORK-R16/menu-link.log)

## Evidência ligada

| Verificação | Resultado |
| --- | --- |
| SNES | snescom/sneslink 1.8.1.1, menu/m3nu idênticos, 458.752 B, SHA-256 500f7d9bf3f9ade7eb9d4e831dba2165e277631e39ff5787244681563b652b0e, CRC32 BE19BB3A. Checks banco/header/hooks passaram. |
| Posicionamento | Entrada C566D6, CRC C56DE5, validador C56F63, terminal C5689C. Folgas C1 291 B, C5 36.159 B. WRAM append experimental 7E0904–7E0F3D, 1.594 B; 489 símbolos antigos e tails EXT1 idênticos ao normal. O mapa demonstra posicionamento estático, sem reserva de região imutável para uso físico. |
| Teste de opcodes 65816 | Executou validador, CRC e helpers do renderer ligado em subconjunto de instruções A8/X16 DBR7E DP0. Páginas 0/4/10 aceitaram. CRCs D23EC6B6/B1920220/20F26A92 conferiram com zlib. Recusou 15 mutações de bounds, campos ou IDs. Sete estados CONTROL, CLOSE e rejeição de tipo CONTROL inválido passaram. Renderer entregou Alfa, Aurora, Beta, Cafe e seis linhas vazias em sink de hiprint. Sem execução integral de transporte/PPU/IRQ. |
| STM32 | Arm 13.3.Rel1, bridge R15, manifesto 0. Flash 165.186 B, RAM 35.032 B, ovl1 margem 84 B. Check de overlays, módulos e alcance passou. FIL 552 B, i1_storage_stat 576 B e f_stat 72 B de frame estático. Sem prova de pilha transitiva ou garantia IRQ. |
| Controle | Build SNES com flag desligada passou, mesmo SHA do controle WORK-R10/R13. Igmenu I1 idêntico ao normal. |

[Checks e hashes](../../evidence/WORK-R16/build-checks.log) · [Harness e log](../../evidence/WORK-R16/linked.log) · [ARM](../../evidence/WORK-R16/arm.log) · [Mapa ARM e stack](../../evidence/WORK-R16/arm-map-excerpt.log)

## FatFs e Manager

No Manager feature/library-index e58721095f7b47174c6fe22f1830193bec2c19ea, web/src/app/core/library-store.ts:2684 e 2692 escrevem/removem library.dirty no diretório sd2snes. O caminho R15 coincide. Rodei o FatFs upstream real (ff.c/ccsbcs.c), com i1_fat.c e disco de setores em host a partir de imagens FAT12 de bancada contendo a fixture LM-R12. Imagem limpa leu os 564 B exatos, achou Cafe com byte CP1252 E9 e recusou arquivo ausente. Imagem dirty devolveu BAD5. Foram 17 e 3 leituras de setor, zero escritas. O port de host mantém DWORD/LONG/ULONG em 32 bits, usa stubs de clock/dirindex fallback e dispositivo read-only. ASan/UBSan, alinhamento desabilitado devido ao acesso FAT nativo por palavra, LSan desabilitado.

**Contraexemplo de identidade:** a primeira asserção estrita para I1/ALFA.SFC falhou. A repetição confirmou LM_PRESENT também para o alias SFN, embora I1/Alfa.sfc esteja presente e use LFN. A comparação do nome retornado por f_stat não basta quando a biblioteca resolve pelo SFN. O teste registra o resultado sem mascará-lo como cobertura anti-alias. Prova canônica deve enumerar o nome real e excluir aliases, ou restringir a fixture a uma política de nomes previamente comprovada e aprovada. Isso permanece fora da admissão. [Teste e resultado](../../evidence/WORK-R16/fat-image.log).

## Bloqueios e próximo passo

O menu nativo pode emprestar C5 para outros modos. O CRC/ranges e a revogação de owner durante SysInfo, mudança de contexto e restage continuam sem prova. Após FENCE o caminho do cliente só renderiza texto e gira localmente no fonte, mas o NMI nativo e seus helpers ainda precisam da prova transitiva com modo clássico. Enquanto estiver em menu nativo, RX OTG/CDC, IRQ e Link podem interferir após amostragem. SD-DMA, áudio, CRC e reset ainda requerem transferência explícita de posse. Não ativei bloqueio global de USB nem alterei startup. A entrada resident futura só pode pular para C5 após restage comprovado e admissão positiva, com NMI/render clássico e ingressos isolados.

D24, R03, produção, FPGA, INBOX e cartões preservados. Nenhum pacote físico, instalação ou aprovação de manifesto.

## Reprodução

Use a sequência R15 documentada, copie UI-R18/i1-client.a65 para snes e aplique ui-link-from-r18.patch. Build passando LIBRARY_I1=1 em make -C snes -j1 menu.bin m3nu.bin igmenu.bin map e no build ARM da R15. O harness recebe diretório snes e diretório evidence. Para FAT, copie ff.c, ff.h, ffconf.h, integer.h, diskio.h, dirindex.h, ccsbcs.c, i1_fat.c, i1_storage.h e lm_i1.h a pasta temporária. Coloque ccsbcs.c em option/, adapte typedefs de 32 bits nessa cópia e use config.h com stdint.h e uart.h com stdio.h. Compile fat-image.c com ff.c, option/ccsbcs.c e i1_fat.c usando -std=gnu99 -ffunction-sections -fdata-sections -Wl,--gc-sections -fsanitize=address,undefined -fno-sanitize=alignment -no-pie -I . . Crie FAT12 com mformat -C -f 1440, adicione diretórios e arquivos do fixture com mmd/mcopy e derive a cópia dirty acrescentando sd2snes/library.dirty. Execute runner com imagem, arquivo library.idx da fixture e literal clean ou dirty.
