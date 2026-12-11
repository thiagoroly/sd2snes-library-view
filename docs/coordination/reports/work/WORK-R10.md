# WORK-R10 — Build isolado D17

**STM32 compile-only passou com digest sentinela. Menu D17 bloqueado no linker por 3.010 bytes em C6.** G1 básico STM32 preservado, G2 aberto.

Checkout isolado upstream 3f61965fcf2ba3dd934c91750264dbacec7ab8fd. Coordenação lida em d792ceec0c4c3c6fbc89d71431b1fa0923e367db. FW-R13, UI-R13, WORK-R09 e FW-R14 passaram em git apply --check e aplicação sucessiva. O UI-R14 original falhou em dois hunks, um sem contexto final e outro com uma linha vazia a mais no EOF. O diff regenerado preserva as mudanças funcionais R14 e passa em git apply --check e diff --check. Core R13 continua byte a byte igual. [Proveniência](../../evidence/WORK-R10/provenance.log) · [Diff de contexto](../../evidence/WORK-R10/ui-r14-context.patch).

| Alvo | Resultado |
| --- | --- |
| Menu D17 | snescom 1.8.1.1 montou os objetos. sneslink exigiu 68.546 B em C6 de 65.536 B disponíveis. O guard do Makefile rejeitou menu.bin e m3nu.bin. A posição 10000 registrada para objeto 102 é inválida. C1FEFD é última base de objeto observada, sem prova de folga final. Header, hooks e tails EXT1 D17 não verificáveis sem link válido. |
| WRAM | Comparação dos símbolos dos dois objetos de dados confirma os offsets anteriores e append de 111 B, deslocando a sentinela _END de 0904 para 0973. |
| Controle upstream | Build separado com menu e m3nu de 458.752 B, idênticos e com checks de banco, header e hooks. igmenu D17 igual ao controle. |
| Primeiro STM32 | GCC Arm 13.3.Rel1, GNU awk 5.3.2 (R03 usou 5.4.0). Extração do ZX0 mini FPGA oficial verificada com o script R03. Após recuperar autoconf.h vazio da tentativa sem gawk, residente e overlays linkaram mas ovlreach falhou porque LTO eliminou usbint_handler inerte. |
| STM32 final | noipa + used sob BRAM8_DIAG preservam o root para o verificador original. Compile-only passou com overlays 1/2/5/6/7, módulos, modcheck e verificadores de overlays ativos. ovlreach confirma que o root USB tem um nó e nenhuma chamada indireta. Digest sentinela zero porque não há menu D17 válido. |

[Link D17](../../evidence/WORK-R10/menu-d17-link.log) · [Primeiro link STM32](../../evidence/WORK-R10/stm32-first-link.log) · [Build final STM32](../../evidence/WORK-R10/stm32-compile-only.log) · [Patch do root USB](../../evidence/WORK-R10/usb-root.patch) · [Mapa e símbolos](../../evidence/WORK-R10/placement.log).

O estado do core ocupa 132 B. Stack estático individual em bytes: gate 16, CRC 88, loop D1 48, lock 8, SysTick 8 e TIM2 0. Entre início do heap e topo do stack há 38.212 B compartilhados. O máximo transitivo, heap ativo e empilhamento de exceções seguem sem prova. ovl1 ficou 84 B antes do FIL. Repetir medidas com digest real por causa do LTO.

## Gates e caminhos de boot

Runner compila os corpos reais do gate/allowlist com opcodes do checkout e dependências simuladas. GCC estrito, ASan e UBSan passaram em 256 opcodes, 63 máscaras não vazias de proprietários, dois offloads, falta de pair, falha de digest e caso positivo. LSan desabilitado por ptrace. LOAD_LANG, LOAD_MENU_SPC, SAVE_CFG, LOAD_AUTOBOOT, RADIO e LINK_GAME são recusados. Core/fixtures permaneceram congelados e o replay anterior não foi repetido. [Runner](../../evidence/WORK-R10/check-gates.py) · [Log](../../evidence/WORK-R10/gates.log).

- Em snes/main.a65:229–238, configuração persistida chega a cjk_lang_sync. Japonês ou chinês ainda ausente de WRAM aciona LOAD_LANG em snes/cjk.a65:2068–2144. O MCU trava antes de responder. Mesmo se o cliente esgotar a espera e cair para inglês, o MCU não atende o READDIR seguinte. Com música habilitada, snes/filesel.a65:1069 chama menu_bgm_load e snes/spcplay.a65:20–28 espera sem limite MCU_CMD zerar após LOAD_MENU_SPC. Isso pode travar mesmo sem .spc no cartão. SAVE_CFG em snes/menu.a65:1983 também bloqueia o caminho de salvar configuração.
- R14 desativa theme/font e checa digest novamente em SI2 e 5B. O loader transmite em src/memory.c:388–430, com mapa do menu configurado em src/main.c perto de set_rom_mask. Capas usam SRAM_COVER_ADDR via src/menucmd.c:135 e src/cover.c, fora de C0–C6. O caminho permitido auditado não demonstrou mutação inevitável dentro de C0–C6. Leitura após boot, posse e tempo do CRC seguem sem prova positiva. Cada scan faz 7.168 leituras de 64 B, e a espera UI também inclui publicação SysInfo e acesso SD.
- Cliente limpa magic e fw_str24 e exige duas leituras válidas. src/sysloop.c:31–47 invalida o bloco, escreve ID após gate positivo e publica magic0 por último. src/snes.c:767 retorna o primeiro comando antes dos serviços nativos. src/main.c:488–491 trata 5B antes do echo. USB Init/Connect/IRQ e CLI estão guardados. Rádio/Link não passam pela allowlist. Estado OTG herdado, SysTick/SD/reset/CIC, watchdog e offload exigem ainda prova de integração. TIM2 sinaliza wake.
- FENCE encerra com render local via gi_call_hiprint e flush BGX delimitado em snes/menubg.a65:913. O NMI continua com DMA/PPU. Sem execução 65816 e prova transitiva no binário, a indicação continua FENCE SENT.

## Próxima decisão

Autorizar variante de boot diagnóstica dedicada. Preservar entry/vetores e mapper 7. Em snes/main.a65, selecionar o executável D1 diretamente antes do trecho de autoboot/CJK/browser de linhas 211–238. Manter inicialização local PPU/NMI e confirmação A/X/B. No MCU, validar a imagem sob reset no caminho de src/main.c:295–365, sem theme/restage, e publicar o ID pareado marker-last com ponto de partida em src/sysloop.c:31–47, sem depender das medições ou overlays do browser. Reusar bramdiag_run, core e fixtures. Medir o mapa do executável reduzido antes de aprovar o pacote. O desenho não foi implementado.

As tabelas D17 têm 10.382 B. Um ensaio em host reconstruiu todas as 358 linhas usando máscara de quatro bytes e valores não zero. A tabela cairia a 7.491 B, ainda 119 B acima da meta de redução, antes do decoder. Nenhum banco foi movido. Alterar apenas a allowlist não resolve C6 nem comprova isolamento.

Nenhum binário ou ZIP de instalação publicado. Nenhuma alteração no INBOX, controle, FPGA, branch produtiva ou core. Nenhum teste físico executado.
