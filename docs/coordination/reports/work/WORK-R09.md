# WORK-R09 — Replay independente e auditoria D1 STM32

**BLOCKED para B1.** O replay no host passou. O gate de aceitação ainda depende de identidade SysInfo publicada separadamente e de um digest anterior às operações que podem alterar a imagem ou trocar seu proprietário. O despacho de 5B também ocorre depois de rotinas nativas da mesma iteração. Aplicado o STOP de C16 antes do build de destino. G1 STM32 básico preservado. G2 aberto.

## Evidências reproduzíveis

INBOX ciclo 16 inicialmente lido no commit 15632e530c1c4ab79c99cb5291d9f5823fc10a36. Checkout separado do upstream v3.0.1 fixado em 3f61965fcf2ba3dd934c91750264dbacec7ab8fd. Os patches R13 passaram em git apply --check separado e combinado, aplicação combinada e diff --check. [Log de aplicação](../../evidence/WORK-R09/apply.log).

O runner importa os JSON literais WORK-R08 e UI-R13 e compila o core extraído pela aplicação do patch real. Compara os 12 bytes de cada reply, cada byte das seis completions sintéticas, fases de ABORT/FENCE e sentinela intacta quando não há resposta. GCC 14.2, avisos estritos, ASan e UBSan. LSan foi desabilitado porque o executor usa ptrace. O core não aloca heap.

| Caso | Intercâmbios | Divergências |
|---|---:|---:|
| Principal | 146 | 0 |
| ABORT idle, partial e BUSY | 19 | 0 |
| TEN | 212 | 0 |

777 probes negativas sem mudança de estado ou output nas entradas testadas. Incluem sequência inválida, opcode inválido, token/source errados em ABORT/FENCE, replay após FENCE e ABORT fora de fase após CLOSE. A negativa após CLOSE explica o timeout possível no cliente original quando B é amostrado nessa fronteira. EMPTY, TWO TEN e seletores ABORT no SNES ficaram NOT RUN. ABORT foi exercitado no core do host. [Runner](../../evidence/WORK-R09/replay.py) e [log com hashes dos patches](../../evidence/WORK-R09/replay.log).

Para repetir, defina E como o diretório absoluto evidence da branch de coordenação. Em checkout limpo do upstream fixado, aplique os patches FW-R13 e UI-R13. Execute:

```sh
python3 "$E/WORK-R09/replay.py" "$E" > /tmp/work-r09.c
cc -Isrc -std=c11 -pedantic -Wall -Wextra -Wconversion -Werror \
  -fsanitize=address,undefined -no-pie /tmp/work-r09.c -o /tmp/work-r09
ASAN_OPTIONS=detect_leaks=0 /tmp/work-r09
```

## Auditoria do caminho efetivo dos patches

| Área | Observação estática e consequência |
|---|---|
| 5B e mapper | A tabela nativa em src/snes.h e snes/memmap.i65 termina em LINK_FP 5A. O literal 5B do espelho GSU em E800FF pertence a outro contexto. src/main.c seta mapper 7 na preparação e intercepta 5B antes de echo/dispatch, após retornar de src/snes.c:767. O loop dedicado não escreve mapper. A verificação de propriedade no momento do comando e a inspeção da imagem linkada ficaram pendentes. 5B continua experimental. |
| Ingresso e quiescência | R13 corta USB_Init/CDC_Init/USB_Connect e guarda recv_flit, check_connect e handlers. src/stm32f4xx/usbhw.c liga relógio OTG na inicialização e habilita NVIC na conexão, com ISR própria. As chamadas usuais dos handlers ficam inertes pela guarda. UART STM32 usa polling e cli_entrycheck retorna antes de uart_gotc. Os comandos nativos WIFI_REQ/RADIO e Link em src/menucmd.c continuam presentes. src/snes.c pode consumir SFX e executar module_idle/radio_idle/netblk_host_watch após já observar 5B, antes do teste module_live em main. bramdiag_run corta SFX após o teste e não faz handoff. Propriedade de rádio/DAC/offload e ausência de escritor concorrente precisam de gate comum. |
| Reset, timer e watchdog | bramdiag.c testa reset em vários pontos, mas a publicação marker → clear → RDY deixa uma janela após a última amostra. src/stm32f4xx/timer.c:27–56 mantém SysTick, mudanças SD e reinicialização CIC quando há mudança de reset. TIM2 sinaliza wake. O caminho terminal dorme em loop, sem salto explícito a loader. Fuses/option bytes e comportamento de reset/watchdog no cartucho não foram demonstrados. |
| SI2 fresh e digest | d1_pair limpa apenas magic0. sysinfo_pass escreve o bloco nativo (src/sysinfo.c:238,283), incluindo magic, e src/sysloop.c escreve fw_str diagnóstico separadamente. Há janela entre publicação de magic e substituição de fw_str antigo. O ID exato pode ser lido junto com magic novo e string velha. Digest cobre 458752 bytes lidos antes de theme/font; o retorno de sram_readblock representa comprimento solicitado e o CRC verifica o conteúdo observado. Pair é flag em cache. Assinaturas de bancos no gate C1 recusam alguns empréstimos, sem demonstrar a integridade/restage/lifetime de C6. A checagem de autoboot no preload e module_live na entrada não fecham essas janelas. |
| FENCE e render | Hardware mailbox recebe 12 bytes pelo emit e o caminho terminal chama print local e gira. O core retorna D_FENCE sem escrever reply. O wrapper limpa MCU_CMD e entra em lock sem RDY novo. Sem acesso direto a PARAM no caminho após emit; reset.a65 faz NMI de upload e despacha BGX/CJK/mouse. gi_call_hiprint é wrapper de render. Falta fechar efeitos transitivos e validar estados DBR/DP, mapa e IRQ no executável. FENCE SENT é o que a UI pode afirmar. |

## Correção pontual preservada

[Patch incremental UI](../../evidence/WORK-R09/ui-display-fence.patch), sobre o patch UI-R13. A leitura continua verificando todos os CRCs, mas retém para exibição os quatro bytes do primeiro payload de cada caso em vez do CLOSE. B deixa de gerar ABORT quando o próximo opcode literal é FENCE, já depois do CLOSE. A alteração foi inspecionada no fonte e teve o contexto validado por Git. A execução em 65816 está pendente. O patch ainda não acrescenta uma tela completa de primeiro erro, CRC separado de CLOSE ou contagem que inclua FENCE; contador atual conta replies validados no caminho da tabela. O offset exibido vem da requisição em curso. Qualquer build pareado materialmente diferente deve receber um novo ID comum no firmware e menu antes de empacotar.

## Pendências para nova autorização

Fechar primeiro a publicação fresh SI2 com marker-last ou protocolo equivalente e provar a posse da imagem diagnóstica após theme/restage, o caminho direto para 5B antes dos serviços nativos e o isolamento de rádio/DAC/SD/reset. São mudanças acopladas que não ficaram demonstradas por uma guarda local. Em seguida rodar build menu → digest → STM32 e conferir banco C1/C6, WRAM/EXT1, ELF, stack/IRQ, overlays, bitstreams e manifesto conforme C16, incluindo o renderer e as métricas reais da UI.

Nenhum binário de destino, ZIP ou candidato físico foi gerado. Nenhuma mudança em produção, nos patches R13 originais, no FPGA, no INBOX ou na baseline WORK-R03. Nenhum teste físico nesta missão. A próxima ação é revisão do gate pela coordenação, não teste no FXPAK Pro.
