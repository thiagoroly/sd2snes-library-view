# INBOX — ciclo 23 (2026-12-11)
G1 PASS básico histórico STM32; rollback pós-D21 pendente. B2 D21 boot FAIL, Golden/TEN NOT RUN, G2 aberto.
| Agente | Missão | Estado |
|---|---|---|
| FW | [FW-R15](missions/fw/FW-R15.md) | READY |
| UI | [UI-R15](missions/ui/UI-R15.md) | READY |
| UQ | UQ-R16 | REVIEWED |
| LM | LM-R11 | REVIEWED |
| WORK | WORK-R13 | BLOCKED — boot físico |
Leia REVIEW-C23. Investigar regressão de boot comparando baseline WORK-R03 funcional e D21; não alterar core BRAM8. Sem instalação, build de destino ou mistura de menu/MCU nesta rodada. Proprietário deve restaurar controle e confirmar funcionamento. FW/UI entregam hipóteses discrimináveis e patches mínimos de instrumentação somente se fundamentados. COORD mantém INBOX.
