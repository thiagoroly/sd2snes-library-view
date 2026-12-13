# WORK-R20 — boot verificável e sessão I1 conjunta

**Execução concluída para revisão. G2 continua aberto.** O sandbox executou o 65816 ligado com o código C de admissão e BRAM, o reader e o FatFs reais. O firmware ARM de medição mantém a publicação inibida. O opt-in padrão conserva o menu travado e `I1_MANIFEST_APPROVED=0`.

## Patch e proveniência

Base upstream `3f61965fcf2ba3dd934c91750264dbacec7ab8fd`, árvore R19 `a71a6c51d829b690401fde8e0c231e628028bf69`. Apliquei o delta FW-R21 com `git apply --check`, corrigi os pontos do C38 e reapliquei o patch final em worktree limpa. Árvore resultante `d631bb225f131b1bb95a8197a1b6d8b72a6ef5fc`. As fontes de FW-R21 e UQ-R20 foram examinadas. O relatório FW-R21 estava ausente no checkout do ciclo.

No modo de prova, o caminho usa o arquivo canônico por comparação de valor, destino `C00000`, tamanho exato de 458.752 bytes e sem offset de contêiner, recore ou combo. Abertura, tamanho, seek, leitura total, posição final e fechamento são validados. O CRC completo `866CE852` é checado em PSRAM **antes** de tema e fonte. Depois do tema, das configurações e da seleção do mapper 7, quatro faixas recebem um novo CRC sob reset. Só então o código registra a geração e libera reset. O modo de prova usa cold boot sem onboarding, handoff ou autoboot. Falha de prova segura o reset e entra no terminal offline. O caminho experimental sem manifesto continua com boot nativo e proprietário de admissão desarmado. Na saída SI2 há nova leitura de reset entre limpar MCU_CMD e publicar RDY.

[Patch](../../evidence/WORK-R20/integration.patch) · [Árvore reproduzida](../../evidence/WORK-R20/replay.log) · [Manifesto candidato desativado](../../evidence/WORK-R20/i1_manifest.candidate.h)

| Faixa ligada, fim exclusivo | CRC32 | Validade |
| --- | --- | --- |
| C0FC36–C0FE19 | 4534B603 | Residente e dados, após escritores de boot |
| C19F24–C19F28 | E4126A8A | JML que entra no residente |
| C1C2A1–C1C2B8 | 0A9FCD85 | Entrada da tabela de Memtest |
| C56616–C57885 | 20E9D54A | Cliente e fonte, verificados no boot e novamente após restage |

O audit de destinos usa a tabela `_GFXPTR_` extraída do binário e os limites de `theme.c`. Fonte, logo, paleta e gradientes ficaram fora das quatro faixas. `manual.c` pode emprestar C5 e a prova por SI2 ocorre depois do restage real de C3–C6. Cover e GameInfo escrevem C9–CB, SFX usa CC–CF e SysInfo escreve FF1200. A recarga passa pelo loop externo com invalidação e provas repetidas. O mapper e o caminho de reset invalidam a geração. CLI fica fora do modo de prova, USB permanece com clock e IRQ desativados, e o caminho selado de SysInfo suprime os produtores nativos, incluindo efeitos do SysTick. A comparação de faixas parte do menu pareado e do cartão controlado. Escritas externas arbitrárias na PSRAM e comportamento elétrico continuam fora da prova.

[Auditoria de escritores](../../evidence/WORK-R20/writers.log) · [Faixas e papéis](../../evidence/WORK-R20/coverage.json)

## Execução 65816 e MCU C

O runner reutiliza o interpretador de opcodes R19 e usa a PSRAM compartilhada como fonte efetiva de fetch. O MCU em C roda cooperativamente com `ucontext` e cede o controle em sleep/delay. São código real o stream de boot extraído de `memory.c`, `fileman_bank`, `psram_stream`, owner, sysloop, sessão BRAM, wire, LM, CRC e FatFs. A imagem FAT12 de leitura contém o menu do sandbox e o índice canônico de 564 B. São simulados os dispositivos e a medição nativa de SysInfo. A marca positiva, ready, token e todos os quadros da sessão vêm do código C. A preparação de boot do host chama as rotinas reais de stream e CRC na ordem do patch e simula a transição do mapper e reset, sem executar o `main` STM32 em host.

- **Positivo:** boot válido, restage sobre C5 deliberadamente alterado, SI2, HELLO e FENCE. Foram 111 quadros, 110 respostas consumidas e um FENCE sem resposta. A saída no sink de VRAM foi Alfa, Aurora, Beta, Cafe, `4DBB7A54 0264 006E`, com padding limpo. SP mínimo observado `1FF6`. O runner verifica ausência de acesso SNES ao mailbox depois de FENCE e segundo consumo do owner recusado.
- **Boot negativo:** imagem errada ou curta, seek, leitura ou fechamento com falha e corrupção de faixa protegida depois do primeiro CRC. Reset perdido antes da verificação final também impediu iniciar o 65816. Uma mudança fora das faixas, na fonte nativa, passou no controle positivo.
- **Sessão negativa:** restauração incompleta, corrupção de C5 após restage e antes do readback, mapper invalidado, DMA ou áudio ocupado, reset antes da marca ou entre CMD-clear e RDY, ID alterado e comando estrangeiro na saída selada. Nenhum desses casos executou C5. O SPI/SD hardware, o timing PPU e o relógio real de IRQ não são simulados. Nos casos sem resposta os contadores de timeout do SNES avançam para a última iteração, como no harness R19.

[Log conjunto](../../evidence/WORK-R20/joint.log) · [Runner](../../evidence/WORK-R20/joint-run.py) · [Dispositivos modelados](../../evidence/WORK-R20/joint.c) · [Preparação do FAT12](../../evidence/WORK-R20/joint-setup.py)

## Build, stack e interrupções

| Variante | Flash STM32 usada | RAM estática | Overlay 1 antes do FIL |
| --- | ---: | ---: | ---: |
| Opt-out | 164.260 B | 29.452 B | 92 B |
| Travado | 149.831 B | 32.718 B | 84 B |
| Sandbox ARM inibido | 161.420 B | 32.718 B | 84 B |

SNES e STM32 compilaram nos três modos. O opt-out preservou o menu e o corpo ARM byte a byte em relação ao R19. Header, hooks, tails, 489 símbolos WRAM e igmenu passaram nas checagens. O binário sandbox SNES preserva o SHA R19 `d805801035d7740051e45a606ef10bd66e94a0a82ab94c6488109f9766679bf5`. No ARM sandbox a inibição inicializada em 1 permanece no ELF e é lida antes de PREPARED. Esse build mede o código ativo e fica vedado à distribuição.

Da desmontagem e dos frames LTO, os caminhos locais conservadores anotados chegam a 376 B no readback inicial, 704 B no restage, 232 B na verificação de preparo e 1.496 B na sessão. A sessão mais profunda passa por pump, callbacks LM e FatFs STAT. O cálculo mantém o frame do chamador mesmo em salto de cauda e inclui ramos genéricos FatFs de escrita que a operação real abre como leitura. Foram fechados os ponteiros de leitura/STAT e de formatação, com os callbacks clock e pump de restage nulos no escopo. Não inclui todos os ramos de boot nativo e de overlay anteriores à prova.

No escopo selado, OTG FS está inibida; SysTick preserva o tick e retorna cedo, TIM2 só é habilitado durante sleep. SysTick tem prioridade mínima via CMSIS, TIM2 permanece no padrão de reset. Os frames de software de referência são 88 B no SysTick incluindo o ramo fora do selo e 0 B em TIM2. Com hard-float, reservei 108 B por entrada de exceção incluindo frame estendido e alinhamento, até duas entradas aninhadas no modelo conservador. Isso dá 1.800 B para a cadeia de sessão anotada com essas interrupções. `__bss_end__=2000803E`, stack em `20010000`, distância geométrica de 32.706 B. O orçamento exclui faults, exceções não modeladas e caminhos nativos anteriores à prova. Nenhum high-water físico foi medido.

[Opt-out](../../evidence/WORK-R20/build-out.log) · [Travado](../../evidence/WORK-R20/build-locked.log) · [Sandbox](../../evidence/WORK-R20/build-sandbox.log) · [Cadeias e frames ARM](../../evidence/WORK-R20/stack.log) · [Guarda ligada](../../evidence/WORK-R20/arm-guards.log)

## Reprodução e próximo gate

1. Aplique `integration.patch` sobre a árvore R19 em três worktrees. Faça `make -C snes -j1 menu.bin m3nu.bin igmenu.bin map` em opt-out, com `LIBRARY_I1=1`, e com `LIBRARY_I1=1 I1_SANDBOX_ENTRY=1`.
2. Gere o manifesto com `FW-R21/gen-manifest.py`, o par sandbox e `coverage.json`. Aplique `sizing-only.patch` apenas à worktree isolada de medição. Use a receita mini FPGA R03, snescom 1.8.1.1, Arm GNU 13.3.Rel1 e GNU awk. Rode `make -C utils`, `make -C src/utils` e `make -C src CONFIG=config-mk3-stm32 -o obj-mk3-stm32/cfgware.h -j7` com a flag correspondente.
3. Execute `joint-setup.py <raiz-R20> <snes-sandbox> <docs/coordination/evidence> <diretório-novo>` e `joint-run.py <snes-sandbox> <snes-travado> <snes-opt-out> <docs/coordination/evidence> <diretório-novo>`. O log de stack é reproduzível com `stack-elf.py <sd2snes.elf> <arm-none-eabi-objdump>`. Os endereços do fechamento de callbacks são específicos desse ELF e precisam nova revisão quando ele mudar.

A coordenação pode revisar o fechamento software com os traces e decidir uma autorização separada. Ainda falta validar execução e tempo físicos de reset, SD/DAC, IRQ e PPU no FXPAK Pro. A regressão de boot P0 original continua aguardando validação própria. Nenhum pacote, binário de hardware, FPGA ou alteração de produção foi publicado.
