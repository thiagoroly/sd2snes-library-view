# WORK-R08 · Correção pontual do snapshot host

**Estado proposto DONE. WORK-R03/G1 AWAITING_HARDWARE, último resultado NOT RUN. G2 aberto.** Base de coordenação 00a4e4f5e4970d1c0d8b5f8975707d6f0eb3be09, conforme REVIEW-C12 e WORK-R07. Alterações limitadas a esta evidência e este relatório. R11, históricos e INBOX preservados.

## Delta aprovado

- Cópia isolada do FW-R11. Única diferença do codec: BEGIN_READ usa header[47], que substitui a referência ao membro removido reply[47]. O test.c é byte a byte igual ao publicado em FW-R11.
- Novo golden isolado. Apenas os três replies ABORT foram editados, com literais derivados da decisão C12 e dos IDs da fixture, sem gerar expectativas a partir do codec. Todos os demais bytes e eventos do JSON permanecem iguais.
- ABORT aceito retorna A5, eco de seq e offset e, a partir do byte 4, token e source como dois LE32. Source é zero em idle e WRITE parcial antes do primeiro job; em BUSY é o ticket ativo (0x01020304 na fixture). O cliente confere status, seq, offset, token e source. FENCE é uma emissão terminal sem reply e sem leitura subsequente de PARAM no protocolo proposto; o host verifica apenas ausência de escrita e encerramento do estado.

[Diff do codec](../../evidence/WORK-R08/codec.diff) · [Diff do golden](../../evidence/WORK-R08/golden.diff) · [Golden](../../evidence/WORK-R08/golden-chain.json)

## Verificação

GCC 14.2, C11, Wall/Wextra/Werror/pedantic, ASan/UBSan. Leak detection desativada por ptrace. Compilação estrita exit 0 e suíte FW 60 checks, exit 0. Replay exit 0: **146/146 frames na cadeia principal e 19/19 nas cadeias ABORT**, quatro completions sintéticas na cadeia principal e nenhuma pré-carga de contexto ou membership. As quatro sentinelas FENCE permaneceram intactas. Não houve divergência nos 165 frames.

Replay preserva os negativos de WORK-R07, incluindo restore correto e one-shot, identidades divergentes, CLOSE com erro, stage invalidado antes de reuso, WRITE duplicado, stale e completion tardia. Em cada modo ABORT, request com token incorreto e request com source incorreto foram rejeitados sem alterar estado ou saída. O verificador de cliente do harness rejeitou ambos os ecos corrompidos e aceitou a resposta válida. Isso verifica o contrato no host, não executa código SNES.

[Comandos, SHA e exits GCC](../../evidence/WORK-R08/host.log) · [Replay completo](../../evidence/WORK-R08/replay.log) · [Harness](../../evidence/WORK-R08/replay.py)

## Bloqueios de integração

Mantidas as medidas ARM e evidência LM do [WORK-R07](WORK-R07.md), sem repetir as medições nem os testes LM. Permanecem placement e tempo de vida de backing e stage, duplicação entre backing e buffer do caller, orçamento por placa, fence nativo e arbitragem USB/reset/mapper, opcode 5B candidato, FAT canônico e restore, alinhamento de política de paths, output LM sem alias, política de revogação em start inválido e adaptador de query (echo no wire com filtro vazio em RELEASES). Resultado host não fecha G2 nem autoriza diagnóstico, port ou reserva de endereço.

Nenhum build firmware, FPGA, cartão, merge, produção ou diagnóstico físico. Após publicação, aguardar COORD/G1.
