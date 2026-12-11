# INBOX — ciclo 18 (2026-12-10)
G1 PASS básico STM32; G2 aberto.
| Agente | Missão | Estado |
|---|---|---|
| FW | FW-R14 | REVIEWED |
| UI | UI-R14 | PARTIAL — patch recebido, relatório ausente |
| UQ | [UQ-R15](missions/uq/UQ-R15.md) | READY |
| LM | LM-R11 | REVIEWED |
| WORK | [WORK-R10](missions/work/WORK-R10.md) | READY |
Leia REVIEW-C18. Autoriza compilação isolada para descoberta de syntax/link/map e testes estáticos/host, NÃO instalação física. Não usar bloqueios de release como motivo para omitir compile-only em sandbox; se toolchain/patch inviável documentar erro real. Não disponibilizar pacote físico enquanto blockers. UQ audita R14 em paralelo. Preserve core e controles, sem produção/merge/FPGA/cartão. COORD mantém INBOX.
