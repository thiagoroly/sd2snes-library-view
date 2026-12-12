# WORK-R17 — Consolidação I1 sem admissão

**Builds SNES/STM32 com e sem I1 passaram. FAT12 real passou. Entrada nativa continua bloqueada.** G1/B2 D24 restritos preservados e G2 aberto. Sem pacote físico.

## Integração e correções

Reconstituí o upstream 3f61965fcf2ba3dd934c91750264dbacec7ab8fd e a série R15/R16 em worktree isolada. Coordenação observada e6ebfba7be5b123c5472a900a6fe153886450390. FW-R18/offline-owner.patch e LM-R14/canonical-fat.patch passaram em git apply --check e foram aplicados, com as fontes owner/library substituídas pelas de FW-R18. Li o relatório UQ-R18 e as duas fontes UI-R19. A entrada residente UI-R19 termina deliberadamente no diagnóstico vermelho após conferir magics. Não converti esses magics em aprovação.

O delta de consolidação limita a enumeração a quatro componentes e 64 chamadas f_readdir por consulta, recusando por IO ao esgotar o orçamento. Isso limita as chamadas da camada I1, sem impor um limite de tempo ou de setores para o trabalho interno do FatFs. Também troca flush_write sem resultado por verificação de resposta de CMD12 e DAT0 antes de converter TRANS_READ em TRANS_NONE. TRANS_WRITE, TRANS_MID e flags de offload continuam sendo recusados. O retorno de CMD12 e DAT0 não substituem uma prova de inatividade do motor SD-DMA na FPGA.

No cliente ligado, o CRC agora cobre os bytes dos registros validados e exclui os 64 B de header dependentes da sessão. BYTES continua reportando o tamanho lógico total da página em hexadecimal. REPLIES conta as respostas recebidas pelo cliente, sem confundir FENCE SENT com recebimento. Nenhum contador desta entrega mede latência. O CRC esperado dos quatro registros é **4DBB7A54** para **612 B lógicos**. Não houve mudança no protocolo ou no core congelado.

[Patch incremental](../../evidence/WORK-R17/consolidation-fixes.patch) · [Teste de opcodes ligado](../../evidence/WORK-R17/linked.log)

## Testes

| Verificação | Resultado |
| --- | --- |
| FAT12 inicial | As duas imagens LM-R14 falharam no mount. O gerador omitia BS_FilSysType, exigido por check_fs do FatFs R0.11. Corrigi a cópia do gerador com FAT12 no offset 54. A fixture library.idx congelada não mudou. |
| FAT12 final | Usando ff.c/ccsbcs.c reais, wrapper I1 e dispositivo de setores host, passaram imagem limpa, dirty e raiz cheia. Respectivamente 34, 3 e 9 leituras de setor, zero escritas. Conferidos: leitura exata 564 B, LFN, SFN-only canônico, SFN alias rejeitado, caixa, CP1252, LFN não representável, pasta aninhada, traversal, IO injetado, dirty e limite de enumeração. Manager e58721095f7b47174c6fe22f1830193bec2c19ea confirma sd2snes/library.dirty. |
| SNES | Build opt-in e opt-out com checks banco/header/hook. menu/m3nu I1 iguais, 458.752 B, CRC32 F3677304. C1 livre 291 B e C5 livre 36.154 B. WRAM mantém 489 símbolos prévios e append de 1.594 B em 7E0904–7E0F3D, tails EXT1 iguais. Igmenu igual ao controle. |
| Cliente ligado | Harness de subconjunto 65816 executou CRC e validação de páginas 0/4/10, 15 mutações inválidas, sete controles e CLOSE, e capturou Alfa/Aurora/Beta/Cafe no sink de hiprint. Alterar token/nonce/ticket manteve o CRC dos registros e exigiu identidade exata. CRCs 00000000, 4DBB7A54 e 8B9EAA18. Sem emulação do transporte, IRQ, PPU ou FPGA. |
| STM32 | Arm 13.3.Rel1. Opt-in linkou após preservar usbint_handler inerte como root com noipa/used, como em R10, mantendo ovlreach ativo. Opt-out passou após retry -j2 do ICE de jobserver no LTO. FPGA mini extraída do ZIP oficial pela receita de R03. Sem síntese. |

[Primeiro FAT](../../evidence/WORK-R17/fat-original.log) · [FAT final](../../evidence/WORK-R17/fat-final.log) · [Mapas SNES e hashes](../../evidence/WORK-R17/build-checks.log) · [Primeiros erros ARM](../../evidence/WORK-R17/first-arm-failures.log) · [Mapa ARM e IRQ](../../evidence/WORK-R17/arm-map.log)

Opt-in com manifesto 0 ocupou 149.411 B de flash e 32.714 B de RAM, ovl1 com 84 B antes do FIL. FIL dedicado de 552 B. Frame estático do stat subiu para 648 B. O ELF com manifesto bloqueado elimina caminhos de admissão por LTO e não fornece limite de flash/stack para I1 ativo. Tampouco há limite transitivo de stack, IRQ ou I/O provado. Os executáveis gerados não foram publicados.

## Decisão e próximo delta

O opt-in mantém startup nativo. USB/CLI nativos ficam inibidos desde o boot na variante experimental, com OTG em reset/clock desligado e NVIC desabilitada. O ELF mostra apenas disable/clear no IRQ OTG e um root de handler que retorna zero. Não há descarte de fila ativa como método de admissão. Os hooks R18 revogam o arm em reset observado, mapper/restage relevante e comandos nativos. As amostras antes/depois da bomba e publicação diminuem a janela de reset, sem provar atomicidade elétrica. Módulo, áudio, CRC e fila são guardas amostradas. Chat Link ingressa pelo caminho USB inibido, mas não houve captura física ou prova de DMA/IRQ/áudio simultâneos.

**C5 continua emprestável.** O menu ligado ainda não chama a entrada C566D6 e Memtest permanece nativo. O restage FM_OP_BANK precisa retornar antes da prova positiva residente, e qualquer comando nativo seguinte derruba a autorização. O salto para C5 só deve existir após essa prova cobrir código ligado e dependências alcançáveis, com SysInfo fresco e uma autorização consumida uma única vez. O cliente C5 atual ainda contém seu próprio SysInfo e prompt. O próximo delta mínimo deve separar a inicialização de sessão pós-gate da consulta residente e evitar um segundo SysInfo entre o arm e HELLO. O snippet clássico precisa provar geração de fonte, VRAM e NMI clássico com o renderer ligado, incluindo exclusão de helpers BGX e do acesso MSU $2006 quando apropriado. Sem essa prova, não liguei o restage residente, não selecionei Memtest experimental e não publiquei ranges aprovados.

I1_MANIFEST_APPROVED permaneceu 0. R03, D24, R16, produção, FPGA, INBOX e cartões preservados.

## Reprodução

Sobre a pilha R15/R16, aplique offline-owner.patch e canonical-fat.patch, copie i1_owner.c/h e library_i1.c FW-R18, e aplique consolidation-fixes.patch. Use snescom/sneslink 1.8.1.1 e ARM 13.3.Rel1 com as mesmas receitas R16/R03. Execute linked-65816.py com o diretório snes e evidence. Para FAT use a preparação host R16 com fat-image.c e fixture-fat12.py desta pasta, preservando largura 32-bit dos typedefs FatFs na cópia temporária e o dispositivo host somente leitura. Gere a fixture original LM-R12 e passe seu library.idx ao gerador e runner. Não use essas imagens em cartão.
