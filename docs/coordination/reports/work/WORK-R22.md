# WORK-R22 · integração I2 · ciclo 43

**DONE para execução de desenvolvimento. Revisão da coordenação pendente. G2 aberto.** Nenhum pacote físico, manifesto ativo, operação no cartão, FPGA novo, merge ou PICK. O PASS físico anterior continua limitado ao I1 do R21. A execução I2 é computacional.

## Resultado e rastreabilidade

O cliente ligado percorreu páginas e retornou pelo residente. O C real de sessão encerrou o backend, conferiu o drain, pediu reset, recarregou o menu da imagem FAT12 e publicou novo RDY pelo caminho nativo. Em execução separada de trechos do menu restaurado, o 65816 escolheu coldboot, recebeu RDY e pediu READDIR de /. Sem prova de primeiro frame, enumeração nativa completa ou hardware.

- HEAD inicial e0ff3d8. [19e8d82](https://github.com/thiagoroly/sd2snes-library-view/commit/19e8d82eb3eb79bf54a6b8c5c134012cce01e450) introduziu SI2, geração e close. 86146b6 integrou os dois lados. 6baeecc contém correções finais e [evidências](../../evidence/WORK-R22/). Os checkpoints são cumulativos. Aplicar todos.
- Confirmei upstream 3f61965fcf2ba3dd934c91750264dbacec7ab8fd e árvore R19 a71a6c51d829b690401fde8e0c231e628028bf69. O diff do commit local 2187b860 é idêntico a WORK-R20/integration.patch, SHA-256 3a4f8d87ce6706c304c5cb8f14b1d7e190e9ad95f7023d8863627b9a2afecde8. Base d631bb225f131b1bb95a8197a1b6d8b72a6ef5fc, sem candidate-only.patch do R21.
- Branch local work/i2, deltas publicados em Git na coordenação conforme missão. [Replay limpo](../../evidence/WORK-R22/replay.log) dos quatro patches com git apply --index reproduziu b9995dc5add9cdeb2470206b4c2f24fa8972fa20, 21 arquivos, git diff --cached --check passou. Trabalho de FW/UI preservado.

## O que mudou

1. src/sysinfo.c 182–185. O condicional I1 suprimia SI, explicando o aviso de versão. Restaurei os dois bytes. src/i1_owner.c 17–66 e sysloop.c 21–104 separam a consulta nativa da intenção I2. A revisão [C43 rev 1](../../evidence/WORK-R22/wire.md) substitui a string fixa por desafio no restage e intenção com serial consumido antes do eco, limpeza, releitura e expiração. HZ 100 em stm32f4xx/timer.h. O último comando de Link é 5A em src/snes.h 115 e snes/memmap.i65 1610. Mantive o outer 5B experimental e seus offsets existentes.
2. FW-R23/checked-close.patch falhou por contagem de hunk. Recontado e corrigido em i1_fat.c, i1_lm.c e i1_wire.c. O estado 6 já era erro de I/O permitido em CONTROL. A falha de f_close permanece mesmo após revogação e bloqueia novo f_open. src/i2.inc usa estado consumido real, contexto, epoch, ticket e close. A biblioteca encerra o wire e invalida a propriedade antes de recarregar. Não há retorno após ABORT. PREPARE e COMMIT conferem o drain. A guarda de tempo roda também sem comandos.
3. snes/utils/i2.py gera objetos distintos com i2-nav.i65 e i2-wire.i65. CAP precede a primeira consulta. Ticket compartilhado, cursores opacos, validação de contexto/echo/flags, até 10 linhas, B em POLL conclui o trabalho limitado, consome END e CLOSE. O teste achou operandos A16 em entrada A8 no residente (00 em C0FE5E), operação incorreta na continuação por reutilização de A e validação do total restrita à primeira página. Corrigidos nos deltas 03 e 04.
4. [Cauda ligada](../../evidence/WORK-R22/writers.log) em C0FE5B termina A9 5B 8F 00 2A 00 80 FE. Última gravação SNES em 2A00, laço em C0FE82. src/library_i1.c 54–68 exige reset lido antes de restore. src/memory.c 402–478 reaproveita somente o stream estrito, exclui o log NES e a carga geral de jogos. src/i2_restore.inc 1–50 verifica imagem inteira antes do tema, exige overlays, mapper 7, zera estado de restauração, assinatura quente e mailboxes com releitura e verifica faixas antes de liberar. A limpeza sob reset e o novo RDY em src/main.c 527 pertencem ao boot nativo. Nenhum ACK I2 de COMMIT.
5. DIAG coletou oito pares em WRAM, incluindo restage 262144 bytes e 6139 bytes por prova de seleção. O relógio no alvo usa getticks. As chamadas simuladas avançam em pontos cooperativos, sem medir tempo real. Nem os zeros do host nem a fase 7 que inclui navegação estimam o tempo físico. Exibição de tempos, medição local PPU e escala/cache4 ficaram pendentes.

## Testes e limites

[Log de execução](../../evidence/WORK-R22/joint.log) com 35 registros PASS. O harness adapta WORK-R19/20, executa opcodes ligados, C de produção do owner, sysloop, sessão e restore, reader, FatFs e stream. A abertura é permitida apenas no processo de teste por substituição de condicionais em cópia temporária. Usa o trecho real de inicialização de SI, modela o restante dos campos. Emula registradores, PSRAM, pad, VBlank, reset e setores. Bloqueia escrita em disco. Tema, mapper, config, áudio, overlay e serviços nativos usam substitutos no host. O ELF compila as rotinas do alvo.

| Títulos elegíveis | Quadros até COMMIT | Resultado na VRAM |
|---|---:|---|
| 0 | 55 | Dez linhas vazias |
| 1 | 73 | T00 |
| 4 | 125 | Alfa, Aurora, Beta, Cafe |
| 10 | 230 | T00 a T09 |
| 11 | 463 | T00 a T09, T10, volta a T00 a T09 |

Cada caso repetiu a sessão com epoch novo e recusou COMMIT duplicado. A sequência cruzou 255. Exercitei SysInfo antes/depois de FM, intenção velha/expirada/repetida, identidade, fragmentos e reserva, END, seq, ABORT, drain, reset, ausência de COMMIT, timeout de upload, falha de leitura de reset, CRC de faixa, overlay, RDY obsoleto e f_close com reabertura recusada. Em falha de RDY injetada na liberação o código volta a segurar reset. Não há prova elétrica dessa janela. A variante travada não emitiu comandos.

[native.py](../../evidence/WORK-R22/native.py) executa três trechos a partir de GAME_MAIN, cb_wait_mcu e filesel_init com o RDY do MCU. Verifica 0A, FF0000 contendo / e DB0000. Omite a sequência audiovisual intermediária e chamadas de desenho/sincronização de cover. Não executa o serviço READDIR até renderizar a lista. CJK e outras opções podem pedir serviços antes dessa leitura. Não se conclui que 0A seja universalmente o primeiro comando do boot.

## Builds e margens

[Hashes dos três builds](../../evidence/WORK-R22/build.log) e [guarda ARM](../../evidence/WORK-R22/guards.log). Menus pareados 458752 bytes. O opt-out reproduziu R20 byte a byte no SNES. A comparação ARM de 164932 bytes diferiu só nas posições 5–8 (1-based). O sandbox SNES I1 reproduziu d8058010…9bf5 com FENCE intacto. Não substituí o par R21.

| Variante | Flash | RAM | Folga overlay 1 |
|---|---:|---:|---:|
| I2 travado | 150101 | 32886 | 92 |
| I2 medição inibida | 163611 | 32902 | 92 |

O manifesto permanece 0. Medição em cópia separada com inhibit=1 em 0802AA50. C0 livre 124 B na medição e 121 B travado. 489 símbolos nativos preservados, scratch 7E0904 até 7E0F9E, flag 7E0F9F. SP mínimo observado 1FF7 no percurso positivo. [Cobertura](../../evidence/WORK-R22/coverage.json) e auditoria de 356 destinos de chamada/salto e regiões de tema sem interseção. A comparação é estática para os ponteiros ligados.

[Stack](../../evidence/WORK-R22/stack.log) do ELF de medição, cadeia de sessão 1536 B incluindo main, 88 B SysTick, 0 TIM2, duas entradas de exceção de 108 B no modelo R20, subtotal 1840 B. Distância geométrica BSS–stack 32522 B. Não é limite superior da restauração. BRANCH indireto de module_drop e três de tema pendem de fechamento, além do custo interno de overlay. Sem high-water físico.

## Reprodução

Use a árvore R20 verificada e worktrees novas por modo. E aponta para o diretório absoluto docs/coordination/evidence da coordenação. Ferramentas snescom/sneslink 1.8.1.1, awk GNU 5.3.2 como awk, Arm GNU 13.3.Rel1, gcc host e Python 3.12. Use o cfgware.h da receita R20. Reutilizei o cabeçalho preservado no sandbox R20.

```bash
D="$E/WORK-R22"
test "$(git write-tree)" = d631bb225f131b1bb95a8197a1b6d8b72a6ef5fc
for f in "$D"/0*.patch; do git apply --index "$f" || exit 1; done
test "$(git write-tree)" = b9995dc5add9cdeb2470206b4c2f24fa8972fa20
make -C utils && make -C src/utils
make -C snes LIBRARY_I1=1 LIBRARY_I2=1 I1_SANDBOX_ENTRY=1 -j1 menu.bin m3nu.bin igmenu.bin map
make -C src CONFIG=config-mk3-stm32 LIBRARY_I1=1 LIBRARY_I2=1 -o obj-mk3-stm32/cfgware.h -j5
bash "$D/check.sh" "$LOCKED/snes" "$OUT/snes"
```

Para LOCKED omita I1_SANDBOX_ENTRY. Em OUT omita também LIBRARY_I1 e LIBRARY_I2 em ambos os makes. Na cópia de medição aplique somente ali sizing-only.patch após os quatro deltas, antes do build STM32. Rode python3 "$D/stack.py" src/obj-mk3-stm32/sd2snes.elf com o objdump ARM no PATH. Endereços das chamadas indiretas dependem do ELF. O gerador usa âncoras do R20 e requer nova validação se a base mudar.

**Recomendação à coordenação.** Revisar primeiro a restauração com tema e overlays reais, o intervalo entre soltar reset e publicar RDY, e a sequência contínua até a primeira lista do browser. Manter o bloqueio físico. Não há solicitação de troca de arquivos ao proprietário.
