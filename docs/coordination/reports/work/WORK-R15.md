# WORK-R15 — Integração host I1 e link ARM experimental

**Integração em host e build ARM isolado passaram. Admissão nativa continua bloqueada por I1_MANIFEST_APPROVED=0.** G1/B2 D24 restritos preservados. G2 aberto. Nenhum pacote físico criado.

## Resultado

Checkout isolado em 3f61965fcf2ba3dd934c91750264dbacec7ab8fd. Coordenação lida em 6259fc0ddcb29ecc7911902f370ecd922b9ff5d7. FW-R17/native-i1.patch passou em git apply --check e aplicou diretamente sobre upstream. Não apliquei FW-R16 como patch nativo. Usei as fontes FW-R17, TU pública LM-R13 com includes congelados LM-R12, e client-reference.c de UI-R17. O runner original LM-R13, que usa codec FW-R16, passou na primeira execução com 1.471 verificações e 631 intercâmbios. [Proveniência](../../evidence/WORK-R15/provenance.log) · [Log LM-R13](../../evidence/WORK-R15/lm-r13.log).

O bridge conserva epoch e entrega raw48 e contexto atribuído diretamente ao LM. LOCK interrompe a sessão, PENDING é bombeado com orçamento e TERMINAL passa o resultado const ao codec. O codec valida e copia uma vez antes de disponibilizar READ. O buffer intermediário de 1.434 B foi substituído por 64 B para CONTROL, poupando 1.370 B. A cópia que sustenta a página publicada permanece separada da saída do LM, com contexto e ticket ainda pertencentes ao wire. CLOSE e ABORT revogam o backend e fecham o FIL no máximo uma vez. FENCE termina o transporte sem resposta. STOP externo invalida também o wire. Depois de CONTROL de erro, apenas o encerramento por CLOSE ou ABORT é permitido. A bomba nativa reamostra reset antes de cada chamada, inclusive após RDY.

O wrapper FatFs abre somente em FA_READ, comprova contagem exata por f_lseek/f_read, dá NOINDEX4 para ausência e BAD5 para o marker dirty, e distingue IO6. Para os caminhos de ROM projetados, usa CP1252 e confere o nome retornado por f_stat em cada componente, tipo de diretório e arquivo, recusando aliases e travessia. O alvo chama as APIs reais do FatFs. Em host, o pipeline teve armazenamento em memória e um teste separado executou o wrapper contra stubs FatFs. Não houve montagem de imagem FAT real nesta rodada. A regra de caminho do marker e identidade devem ser verificadas com o Manager/cartão de fixture antes da admissão física.

[Patch incremental](../../evidence/WORK-R15/bridge-from-r17.patch) · [Teste do wrapper](../../evidence/WORK-R15/fat-api.log)

## Testes

| Teste | Resultado |
| --- | --- |
| Cliente C UI-R17 → wire real FW-R17 → bridge → LM-R13 TU real | 937 intercâmbios incluindo recusas, uma volta de sequência, sem preseed ou replies simulados. Página 4 títulos com 612 B e Café CP1252, CRC B1920220. Duas páginas de 10 com 1.434 B, CRCs 20F26A92 e 300313E4. |
| Comparação independente | Layout e bytes completos comparados ao esperado em C. CRC reproduzido separadamente com JSON publicado e zlib, com token/nonce e ticket/context desta execução. |
| Fechamento e negativas | CLOSE64, FENCE com sentinela intocada, ABORT após escrita parcial e durante BUSY, marker dirty/ausência/IO diferidos, IO durante leitura, stale ticket, epoch inválido e tentativa de PICK recusados. Oito handles simulados fechados, sem callback após revogação nos casos exercitados. |
| Wrapper FatFs | Stubs confirmaram abertura read-only, dirty/missing/IO, leitura curta e fora de faixa, CP1252, alias/traversal e close idempotente. |

GCC com avisos estritos, ASan e UBSan nos três runners. LSan desligado devido a ptrace. O cliente C é a referência real publicada, sem execução do cliente 65816. A referência anterior cobre busca e RELEASES em FW-R16. O cruzamento com UI-R17 deste ciclo cobre TITLES e CLOSE/FENCE, sem resultado novo de busca/paginação/RELEASES no FW-R17.

[Runner e log](../../evidence/WORK-R15/host.log) · [Oráculo CRC](../../evidence/WORK-R15/crc.log)

## Alvo e limites de liberação

Arm GNU 13.3.Rel1, STM32 LIBRARY_I1=1, mini FPGA extraída do ZIP oficial com o script WORK-R03. Compilei e linkei o checkout isolado com mantidos os checks de módulos e overlays. ELF observado: flash 165.186/212.480 B, RAM 35.032/65.424 B, .text 122.494 B, .bss 18.568 B. A margem de ovl1 antes de FIL do loader foi 84 B. Símbolos do caminho mostram FIL dedicado 552 B, estado LM 1.760 B, saída LM 1.434 B, Session 376 B, backing publicado 1.370 B e CONTROL64, juntos 5.556 B antes de flags/alinhamento. Frames ARM estáticos de exemplo: wire_exchange 136 B, wire_pump 104 B, complete 64 B, stat wrapper 576 B, FatFs f_stat 72 B. O mapa mostra heap em 20008948 e stack em 20010000. Espaço geométrico compartilhado não comprova pico transitivo, callbacks, IRQ ou ausência de colisão com uso nativo. Não houve síntese, publicação de binário ou criação de imagem de cartão.

[Log ARM final](../../evidence/WORK-R15/arm-final.log) · [Mapa e stack](../../evidence/WORK-R15/arm-map-excerpt.log)

O caminho nativo intercepta 5B antes dos serviços principais e o loop terminal não entrega controlo a um loader. O manifesto padrão permanece 0. A guarda atual mede pendências e owners amostrados, mas não bloqueia ingressos OTG/CDC, não prova ausência de RX concorrente após a coleta, nem prova quiescência DAC/SD-DMA. O SysTick já tem condição offline, TIM2 e o IRQ USB ainda existem. A geração de menu e o mapper7 são registrados em torno da seleção normal, porém não há prova de owner e de ranges imutáveis durante comandos nativos, restage e até a admissão. O validador 65816 parcial UI-R17 está proposto em C5, banco emprestável no menu nativo. Não foi possível verificar um binário SNES I1 completo ou reservar WRAM/EXT1 porque a entrada/cliente/link 65816 desta integração ainda não estavam disponíveis no snapshot de execução.

Próximo passo é integrar a entrada e transporte 65816 reais e provar a localização imutável, a revogação de owner e o bloqueio de ingressos antes de considerar a aprovação do manifesto. O relatório não aprova B2. Nenhuma alteração em D24, controles, FPGA, produção, INBOX ou fixtures congelados.

## Reprodução

Aplique native-i1.patch em upstream fixo. Copie os seis arquivos FW-R17 .c/.h publicados para src e lm_i1.c/h de LM-R13 para src. Copie adapter.c/pipeline.c/reader.c de LM-R12 para LM-R12/ na raiz. Aplique bridge-from-r17.patch. Use fixture.py de LM-R12 e fixture-ten.py de LM-R13 em diretórios novos. Compile host-i1.c incluindo src e evidence/UI-R17 e linkando src/i1_wire.c, src/i1_lm.c e src/lm_i1.c, com -std=c99 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -g -no-pie. Passe os dois library.idx no runner na ordem quatro/dez. fat-api-test.c usa os mesmos flags e src/i1_fat.c. Para ARM, faça make -C utils e make -C src/utils, prepare cfgware.h pela receita WORK-R03, gere autoconf.h e rode make -C src CONFIG=config-mk3-stm32 LIBRARY_I1=1 -o obj-mk3-stm32/cfgware.h. Preserve I1_MANIFEST_APPROVED=0.
