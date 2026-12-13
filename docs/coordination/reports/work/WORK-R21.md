# WORK-R21 — candidato I1 para revisão

**Pacote de revisão disponível. G2 segue aberto.** A autorização deste ciclo cobre construção e revisão. A instalação e o teste físico dependem de decisão separada da coordenação.

| Artefato | Tamanho | SHA-256 |
| --- | ---: | --- |
| WORK-R21-I1-REVIEW-ONLY.zip | 733.498 B | `2d4a135ad6d370baf3caefd9a0cf59f2a874b8b270de2341e08bbdb77dcec365` |
| firmware.stm | 162.056 B | `f6e5d7b80c5fd0314e71425b0c12ffd087d7b0691fcdff5b07adefb7372a8a25` |
| menu.bin / m3nu.bin | 458.752 B cada | `d805801035d7740051e45a606ef10bd66e94a0a82ab94c6488109f9766679bf5` |
| FPGA base oficial | 169.008 B | `25442ae6484abcb68415d5013132f97205ba26581c5790eabcd20f34d3e60f96` |
| library.idx sintético | 564 B | `e3000b1c9507f492d77f532f2879f738be88474c0ab8f165b87d38175c355a73` |

[Arquivo de revisão](https://chatgpt.com/library?file_id=libfile_e5a80b9b0a5481919a3bc78e929a7d9a&account_id=personal) · [Manifesto integral](../../evidence/WORK-R21/MANIFEST.tsv) · [FPGA e base oficial](../../evidence/WORK-R21/OFFICIAL.tsv) · [Procedimento para revisão](../../evidence/WORK-R21/REVIEW-ONLY.md)

## Build e proveniência

A worktree isolada parte da árvore R20 `d631bb225f131b1bb95a8197a1b6d8b72a6ef5fc`, commit local `2187b860a93ec5ad7ab01cdba2c5264597f19341`. Usei snescom/sneslink 1.8.1.1, Arm GNU 13.3.Rel1 e GNU awk. O SNES foi montado com `LIBRARY_I1=1 I1_SANDBOX_ENTRY=1`. Gere o manifesto com `FW-R21/gen-manifest.py` a partir do par e de `coverage.json` e aplique a aprovação local reproduzida em `candidate-only.patch`. A inibição de sizing existe em outro build e ficou fora deste ELF. As fontes padrão de desenvolvimento mantêm o manifesto em 0 e a entrada travada.

Para reconstruir STM32, extraia a mini FPGA com `WORK-R03/extract-cfgware.py` do ZIP oficial v3.0.1, cujo SHA é `be4befb7285d021d385e75fe439a511d3021b8536190b47b26dfae63a63e6478`. Comparei o cabeçalho regenerado com o usado no build. Rode `make -C utils`, `make -C src/utils` e `make -C src LIBRARY_I1=1 CONFIG=config-mk3-stm32 -o obj-mk3-stm32/cfgware.h -j7`. O `package.py` recebe raiz do build, ZIP oficial, fixture LM-R12, destino do ZIP e diretório de evidências. Use os hashes deste pacote para identificar a entrega. Novo build pode gerar outro identificador.

A identidade é `3.0.1-I1B8-01`, CRC de boot `866CE852`, ID dos cinco overlays `D6E794AC`. O empacotador conferiu os cinco IDs contra o cabeçalho STM32, comprimentos e CRCs dos overlays, menu pareado, FPGA base oficial byte a byte, SHA e tamanho de todos os 26 arquivos e releitura completa do ZIP. Os seis placeholders são texto e são rotulados como arquivos que não são ROMs. As outras dependências do FPGA permanecem da release oficial intacta.

## Boot, sessão e limites

No STM32, `snes_init` limpa o nível do GPIO de reset e `snes_reset(1)` dirige a linha baixa. `snes_reset(0)` deixa de dirigi-la e `get_snes_reset` lê a entrada invertida. Durante o caminho candidato, a exibição bootstrap que liberaria reset, onboarding, handoff e autoboot são evitados. O FPGA base vem da release e sua programação precede o carregamento. O caminho de menu comum identifica HiROM com offset 0, usa `load_rom` sem flags de espera de jogo, faz stream para C00000 e verifica o CRC completo antes de tema. Após tema e seleção do mapper 7, a prova das faixas ocorre ainda sob reset. A desmontagem confirma duas chamadas a `i1_boot_verify`, o literal `866CE852`, a transição de sucesso sem byte de inibição e o ramo para a sessão real. Falhas de prova conservam reset. Isso verifica o caminho de software, com o nível elétrico e o tempo de estabilização reservados para o teste físico.

O inventário de escrita foi conferido sobre o mapa final. Os destinos de tema e font ficam fora das faixas atestadas. O empréstimo C5 exige restage e CRC antes do primeiro fetch C5. O selo mantém o dispatcher nativo e os produtores de PSRAM fora do caminho. A checagem de USB desativa clock/IRQ, SysTick retorna cedo durante a posse, TIM2 de sleep é transitório e o owner verifica quiet, SD-DMA e parada dos produtores de áudio. Escritores externos arbitrários e comportamento elétrico estão fora desse escopo.

Reexecutei o harness conjunto R20 sobre o código final e o menu montado, sem replay separado de componentes congelados. Os positivos passaram com 111 quadros observados, 110 replies consumidas e FENCE sem resposta. O sink mostrou Alfa, Aurora, Beta e Cafe, 612 bytes, CRC de linhas `4DBB7A54`. Nenhum acesso ao mailbox após FENCE. Os mesmos 7 cenários de boot recusado e 9 de sessão recusada permaneceram sem execução indevida de C5. O teste usa FatFs e o protocolo C reais em dispositivos simulados. A contagem de replies é observação do harness.

| Medição final | Valor |
| --- | ---: |
| Flash STM32 | 161.392 B de 212.480 B |
| RAM estática | 32.718 B de 65.424 B |
| Overlay 1 até o FIL | 84 B |
| Cadeia direta de sessão | 1.496 B |
| Sessão com IRQ modeladas | até 1.800 B no escopo analisado |
| Menor SP do 65816 no harness | `1FF6` |

A cadeia do ELF final foi recalculada com os novos endereços de callback, incluindo leitura, STAT e formatação. O limite modelado acrescenta 88 B de software de IRQ e até duas entradas de 108 B com contexto FP e alinhamento. Ele cobre a sessão anotada, e não o boot nativo inteiro nem faults. Os verificadores de overlays, cabeçalho, hook e bancos passaram.

[Build](../../evidence/WORK-R21/build.log) · [Guards do ELF](../../evidence/WORK-R21/arm-guards.log) · [Stack](../../evidence/WORK-R21/stack.log) · [Teste conjunto](../../evidence/WORK-R21/joint.log) · [Mapa e escritores](../../evidence/WORK-R21/writers.log)

## Gate físico pendente

A primeira etapa, após autorização, é **boot P0**, browser, capa e SysInfo antes de selecionar I1. Só então se observa a sessão offline no cartão descartável. D24 serve de controle histórico, com restauração oficial reportada no STM32. A restauração deste candidato exige a base oficial inteira, boot a frio, SysInfo, operação nativa (incluindo Memory test no lugar de Library I1), capa, partida e retorno da ROM de controle. O número genérico `3.0.1` em SysInfo é compartilhado e sozinho não certifica o conteúdo do MCU. O candidato ativo recusa o menu stock pelo CRC, portanto a inicialização funcional com o menu stock paritário é uma evidência adicional da restauração. G2, boot P0 original e timing físico de PPU, SD/DAC e reset continuam sem resultado novo em hardware.
