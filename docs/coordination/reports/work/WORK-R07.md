# WORK-R07 · Validação final host do snapshot R11

**Estado proposto: DONE para execução. G1 NOT RUN, G2 aberto.** Snapshot congelado 261c5b471cb6ef202718c437c3ecaaf8b43cf851. Lidos REVIEW-C11, FW/UI/LM/UQ-R11 e WORK-R06. Nenhum candidato alterado, sem build integrado, FPGA, cartão ou diagnóstico físico.

## Build e intercâmbio

GCC 14.2.0, C11, Wall/Wextra/Werror/pedantic, ASan/UBSan, sem PIE. Leak detection desativada por ptrace. Os hashes dos arquivos publicados, comandos e exits estão no log host.

| Validação | Resultado |
| --- | --- |
| FW-R11 original | Compile exit 1. codec.c:97 acessa Session.reply[47], membro removido ao dividir header e backing. Run original NOT RUN. |
| FW-R11 diagnóstico | Cópia em scratch com uma troca reply[47] → header[47], sem alteração de comportamento de ABORT, golden ou candidato congelado. Compile exit 0, 60 checks/exit 0. Patch e SHA da cópia nas evidências. |
| UI-R11 cadeia principal × FW diagnóstico | **146/146 frames iguais** em 12 bytes ou FENCE sem escrita, quatro completions sintéticas aceitas. Session começou zerada com apenas ponteiro/capacidade do backing conectados. Contextos 1/2 e membership surgiram do fluxo normal, sem preseed. |
| UI-R11 ABORT × FW diagnóstico | **16/19 frames iguais**, três divergências, uma por modo idle/partial/BUSY. A5/seq/offset coincidem; JSON espera zero8, FW ecoa token e source. No BUSY o source é o ticket corrente, nos outros dois é zero. Replay completo exit 1 e quatro FENCE preservaram todos os 12 bytes sentinela. |
| LM-R11 original | Compile exit 0, 93 checks/exit 0. Singleton e 256 releases, paginação reversa, erro, invalidação e vida útil de PICK. |
| LM-R11 provas adicionais | Compile/exit 0, 41 checks. Nenhum diagnóstico ASan/UBSan nas execuções acima. |

O replay não interpreta transporte FAIL como licença para alterar a fixture. Os negativos de ACK antigo/marker incompleto, token zero (validação adicional do cliente), WRITE duplicado, source incorreto no FENCE, stale após FENCE e late completion depois de BUSY ABORT passaram na cópia diagnóstica. Testei restore_once correto, replay, epoch/token/context/source-ticket/ordinal/path divergentes, CLOSE com BAD sem autorização de restore e invalidação antes de reutilizar backing. As verificações observam o modelo host. Não provam atomicidade, ordem no barramento ou quiescência real. O guard lexical FW rejeita traversal, mas aceita /CON.txt. Política lexical LM é mais restritiva. Canonicalização FAT e revalidação nativa continuam necessárias.

LM: tentativa prematura/curta consome stage e limpa o primeiro byte de output; cópia repetida rejeita. MISSING, IO, grupo/record alterado, página/contexto novo e epoch errado invalidam a cópia. Novo start inválido deixa stage anterior vivo. Output em alias exato com scratch retorna DONE mas perde o caminho; API declara não-alias como precondição de caller. Melhor documentar ownership e assert do adaptador. O golden carrega a query Mario no wire de RELEASES/PICK; LM start_view rejeita qn não zero em RELEASES. O adaptador deve manter a query para vínculo/echo wire e passar filtro vazio para RELEASES. Não há teste de integração desse adaptador. Snapshot imutável, serialização de callbacks, FAT alias e path revalidado na navegação permanecem premissas.

[Builds, SHA e exits](../../evidence/WORK-R07/host.log) · [Patch diagnóstico](../../evidence/WORK-R07/fw-compile.patch) · [Replay e negativos](../../evidence/WORK-R07/replay.log) · [Executor do golden](../../evidence/WORK-R07/replay.py) · [Probe LM](../../evidence/WORK-R07/lm-probe.log)

## Medidas e fases

Arm GNU 13.3.Rel1, Cortex-M3 Thumb -Os -fstack-usage, compile-only. Cores medidos por wrappers que chamam componentes reais. FW medidas da cópia diagnóstica. Nenhum link ou estimate de ELF por placa.

| Estado | Host x86-64 | ARM |
| --- | ---: | ---: |
| FW Session | 400 B | 376 B |
| LM cache / reader / pipeline | 560 / 176 / 1032 B | 552 / 168 / 1008 B |
| LM pick / row / cursor | 112 / 12 / 32 B | 104 / 12 / 32 B |
| FW backing de payload / staging caller contíguo máximo | 1370 / 1434 B | 1370 / 1434 B de capacidade requerida, fora de Session |

FW core .text 3300 B, LM core .text 5724 B, .bss zero nos dois wrappers. Runners têm tamanhos separados: FW .text + startup 5800 B, .bss 4 B, main frame 2392 B (inclui backing e fixtures locais); LM .text + startup 9904 B, .bss 32780 B (dados de teste), main frame 2320 B. Frames ARM locais FW exchange/complete/restore 112/64/24 B, helper path 40 B. LM open/page/start 32/72/168 B, pick_begin/tick/copy 32/40/24 B, helpers byte/path 32/48 B. Frames individuais não implicam soma máxima de call chain nem incluem FatFs, driver, IRQ, USB ou política de overlay.

| Fase | Objetos vivos e condição de reuso |
| --- | --- |
| Sessão + scan | FW376 e LM1728 por sizeof ARM, subtotal 2104 B se simultâneos. Cache contém setor512. Nenhum aproveitamento de sobra física inferido. |
| Projeção + completion | Pelas APIs de host, caller até1434 e backing até1370 coexistem com Session: até3080 B só nesse conjunto, antes de somar estados LM ainda vivos. Remover duplicação exige serialização/validação incremental e contrato de callbacks; nenhum endereço reservado. |
| Envio/END | Backing congelado do primeiro READ até END. Header/context e membership na Session. Não reusar sob retry, cancelamento ou callback pendente. |
| PICK | pick104 reutiliza raw/path do pipeline; a sua presença soma ao estado anterior. Output LM de até255 B é separado; wire PATH absoluto é 256 B. Nenhuma cópia em alias. |
| CLOSE/FENCE/restore | Path permanece em backing até consumo ou invalidação. CLOSE DONE autoriza somente o fluxo host previsto; CLOSE erro invalida, FENCE encerra sem reply. Antes de emprestar memória a ROM/save/USB/reset, invalidar stage e parar callbacks. |

[Comandos ARM, sizeof por rodata, seção e frames](../../evidence/WORK-R07/arm.log)

## Checklist G2 e diagnóstico mínimo futuro

- Compilar candidato congelado FW: **FAIL**, corrigir membro em nova revisão. Igualdade integral do golden: **FAIL**, COORD precisa escolher zero8 ou eco e ajustar contrato, ambos os lados e golden em revisão explícita. Cadeia positiva, FENCE sentinela e negativos delimitados: PASS somente no diagnóstico host.
- LM unit/paginação/stage: PASS host, com semântica de start rejeitado, alias e adaptador de query a explicitar. Faltam snapshot real, FAT/read identity, envelope de restore nativo, ABI/opcode e budgets/mapas por placa.
- Após G1 oficial/rebuild e autorização separada, ensaio mínimo sintético da BRAM8: payloads sem ROM/SD, trace de owner, sequência/offset, publicação marker-last e ready; canários nos limites do mailbox e nas áreas persistentes; comparar RTT e página em host/barramento. Repetir ABORT em idle/partial/BUSY e transferências suportadas com USB enfileirado. Verificar FENCE final sem leitura PARAM posterior, readiness nativa sob mapper estável e reset com quiescência demonstrada antes de devolver memória. Se falhar, não habilitar lançamento ou port.
- **G1 físico permanece AWAITING_HARDWARE em WORK-R03.** Nenhum PASS físico ou diagnóstico executado. COORD consolida estado e decide correções concretas.
