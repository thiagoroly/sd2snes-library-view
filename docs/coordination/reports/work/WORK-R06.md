# WORK-R06 · Pipeline e transporte em host

**Estado proposto DONE. G1 NOT RUN, G2 aberto.** Snapshot inicial bcac068675f5606863e5568171d6f0ed87ce5e1c; complementado com FW-R10 do HEAD observado 5b55015b4ef62d65a96c5260520b6f3f9c7407c8. Referência de transporte 8B da REVIEW-C09. Nenhum código de produção, candidato congelado, INBOX, cartão ou FPGA tocado.

## Resultados executados

GCC 14.2.0, C11, Wall/Wextra/Werror/pedantic, ASan/UBSan, no-pie, detect_leaks=0 por ptrace. Logs guardam comandos, SHA e exits.

| Entrada publicada | Resultado |
| --- | --- |
| FW-R09 lifecycle-host.c | 49 checks, exit 0 |
| LM-R09 test.c | Original exit 1 na compilação estrita: misleading-indentation em pipeline.c:32. Retry com somente esse aviso fora de Werror, sem editar os arquivos: 45 checks, exit 0. |
| LM-R10 test.c | 64 checks, exit 0; inclui paginação de 256 releases e seleção read-only |
| FW-R10 codec-host.c | 135 checks, exit 0 |
| UI-R10 golden contra FW-R10 | PICK passou com pré-condição declarada de RELEASES consumida. TITLES falhou na completion: sessão nova do C atribui contexto 1, golden espera 0x01020304. As falhas seguintes no fluxo foram em cascata, total 30 divergências. |
| UI-R10 com pré-condição explícita de contador | Novo replay, golden e C intactos; apenas harness pré-carrega context_id=0x01020303 antes de BEGIN_WRITE de TITLES. Zero divergências. Não comprova que o golden original representa um HELLO seguido do primeiro TITLES numa sessão vazia. |

O replay usa requests e replies independentes do JSON, compara os 12 bytes a cada troca e injeta completion a partir do header/payload lógico antes de POLL. PICK inicializa o estado anterior explicitamente, sem demonstrar o encadeamento real de RELEASES. Reply inalterada de firmware antigo, seq errada e status de erro foram rejeitados. O probe de FENCE usa estado close-ready sintético e verifica que não houve escrita no buffer de saída. Isso não valida a prontidão nativa, a ausência de leitura PARAM no SNES, nem arbitragem USB/reset/mapper.

[Builds host](../../evidence/WORK-R06/host.log) · [Comandos e replay golden](../../evidence/WORK-R06/golden.log) · [Harness](../../evidence/WORK-R06/golden.py)

## Contraprovas

FW-R09 rejeitou ACQUIRE/RELEASE com contexto divergente, completion atrasada, cursor acima de u32, traversal no validador de row e criação de stage PICK por completion de TITLES. O teste de path é lexical e separado de stage. O protótipo ainda não vincula o path canônico, a identidade verificada e a escrita de stage num fluxo único.

LM-R09, fixture de 33 registros: OPEN exato 2376 passos, scan 3970. Para ambos, teto exato passa e teto menos um retorna LIMIT sem resultado. Short reads no OPEN e no pipeline retornam IO sem publicar. Também passaram os casos de erro de disponibilidade, epoch trocado, query alterada com cursor ativo, âncora falsificada, reverse voltando às dez primeiras rows e permutação com ordinal duplicado. A suíte publicada cobre fallback de representante ausente e consulta case-insensitive. Registros, I/O e stat são sintéticos. Os contadores não são setores FAT nem tempo de SD.

[Log de contraprovas](../../evidence/WORK-R06/probes.log) · [FW](../../evidence/WORK-R06/probe-fw.c) · [LM](../../evidence/WORK-R06/probe-lm.c)

## Dimensões e stack

| Medida | Host x86-64 | ARM Cortex-M3 -Os |
| --- | ---: | ---: |
| LM-R09 cache / reader / pipeline / cursor | 560 / 176 / 1144 / 32 B | 552 / 168 / 1120 / 32 B |
| FW-R09 Session | 40 B | 40 B |
| LM-R10 pipeline / pick | 1024 / 384 B | Não medido neste ciclo |
| FW-R10 Session | Não medido | 1680 B |

Arm GNU 13.3.Rel1 apenas compilou translation units isoladas com -c, -mthumb e -fstack-usage, sem link. LM-R09 objeto .text=3868 B, frames locais open/page/start 32/80/152 B, helper byte 32 B. FW-R09 .text=2576 B e frames request/finish/path_ok 20/16/32 B. FW-R10 .text=4528 B e frames exchange/complete 112/56 B. Objetos FW incluem a suíte autoral renomeada, portanto .text é total do objeto de ensaio e inclui código que não entraria num port. Frames são individuais e excluem chamadas externas, IRQ, driver, FatFs, buffers da plataforma e pressão de stack real. Nenhuma conclusão de encaixe ou latência física.

[Comandos, símbolos, seções e stack](../../evidence/WORK-R06/arm.log)

## Próxima evidência de diagnóstico

Para o próximo ciclo, fixar o contrato de alocação do primeiro contexto no golden e acrescentar fluxo encadeado TITLES→RELEASES→PICK→CLOSE→FENCE. Registrar no host a ordem de publicação do mailbox, última leitura PARAM, readiness nativa e tentativa USB enfileirada. Se G1 passar e a coordenação autorizar diagnóstico físico futuro, medir RTT e duração por página e verificar canários ao redor de BRAM e áreas persistentes, cancelamento e reset com o mesmo cartucho. Nenhuma dessas ações físicas foi executada nesta missão, e nenhuma evidência aprova opcode ou ABI.
