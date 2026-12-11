# WORK-R11 — D2 com boot dedicado e build pareado

**Implementação e build isolado concluídos. Liberação física segue bloqueada.** O menu D2 confirmou 458.752 bytes e linkou com Golden e TEN. O STM32 foi recompilado com o CRC32 real do menu e os cinco overlays correspondentes. Build ID comum 3.0.1-D19B8-03. G1 básico STM32 preservado. G2 aberto.

## Código e reprodução

Base upstream 3f61965fcf2ba3dd934c91750264dbacec7ab8fd e coordenação a31a2d311635fe1398d9ea47335691c69ea17945. Em checkout isolado, aplique em sequência FW-R13/d1-mcu.patch, UI-R13/menu-d1.patch, WORK-R09/ui-display-fence.patch, FW-R14/d1-mcu-incremental.patch, WORK-R10/ui-r14-context.patch e WORK-R10/usb-root.patch. Após essa base D17 aplique [d2-from-d17.patch](../../evidence/WORK-R11/d2-from-d17.patch). A série base passou em git apply --check. O patch incremental final passou em reverse --check no checkout resultante e git diff --check. Core congelado confirmado por cmp com o standalone FW-R13. O protocolo e as fixtures JSON continuam intactos.

- **SNES:** o vetor chama GAME_MAIN dedicado, que prepara WRAM, fonte ASCII, PPU, HDMA e NMI clássicos. Entra direto na escolha A/X/B, sem boot intro, recuperação APU, browser, CJK ou cover sync. B antes de HELLO fecha localmente em POWER OFF. Resta somente a saída terminal após FENCE. O firmware zera a configuração de menu no PSRAM, e o bootstrap não executa a árvore de configurações persistentes.
- **STM32:** startup e programação da FPGA base seguem a infraestrutura upstream. D2 segura reset, fixa mapper 7 e máscara, desativa features e DAC e faz stream síncrono de exatamente 458.752 bytes por FAT para C0–C6. Exige CRC integral sob reset e novamente antes do ID SI2 e de HELLO. A sessão dedicada só atende a consulta SI2, seu reconhecimento de saída 55 e 5B. Marca SI2 por último e sinaliza ready após limpar MCU_CMD. A consulta não carrega overlay nem mede SD. Não há retorno do caminho D2 para o dispatcher nativo.
- **Isolamento:** o startup D2 desabilita OTG IRQ, segura o periférico em reset, desliga seu clock e limpa o pending. A guarda USB e o root do verificador são preservados. UART CLI continua bloqueada. Após o load, SysTick só mantém a base de tempo, e TIM2 acorda o loop. Os gates verificam módulo, rádio, DAC/SFX/música, offload e reset, incluindo nova amostra após CRC. O caminho direto não chama Link/radio/SD depois do load.
- **Posicionamento:** somente o cliente e as tabelas diagnósticas mudaram para C5, com 26.936 bytes livres. C6 conservou 9.477 bytes livres. Foram preservados 489 símbolos de WRAM e os tails C3FF00–C3FFFF/C4D900–C4FFFF, iguais ao controle. Append D2 de 111 bytes. Banco, cabeçalho e hook passaram com os mapas diagnósticos explícitos no verificador original.

Build com snescom/sneslink 1.8.1.1, Arm GNU 13.3.Rel1 e GNU awk 5.3.2. Faça o build em árvore limpa com make -C utils, make -C src/utils e make -C snes BRAM8_DIAG=1 -j1 menu.bin m3nu.bin igmenu.bin map. Verifique cmp, tamanho e CRC32 antes de gerar src/bramdiag_digest.h. Use extract-cfgware.py de WORK-R03 no ZIP oficial, gere src/obj-mk3-stm32/cfgware.h por bin2c, gere autoconf.h e rode make -C src CONFIG=config-mk3-stm32 BRAM8_DIAG=1 -o obj-mk3-stm32/cfgware.h. Nenhuma síntese de FPGA. O primeiro link D2 passou, mas o hookcheck procurava o nome normal main.map. O ajuste agora lê os mapas efetivamente linkados e mantém os mesmos checks.

## Testes e artefatos

| Verificação | Resultado |
| --- | --- |
| Golden/TEN no binário final | 146 + 212 frames, bytes de request/reply e metadados CRC comparados às fixtures independentes. A primeira comparação achou sequência C5 duplicada no WRITE offset 0028 do CLOSE TEN. Corrigidos request/echo para C6, com rebuild e teste PASS. |
| Gate de prontidão em host | GCC estrito com ASan/UBSan. PASS em 63 combinações de bloqueio, dois flags de offload, par ausente, CRC inválido, reset durante CRC e positivo. LSan desabilitado por ptrace. |
| STM32 pareado | CRC32 8F4BC21D. O ELF compara com complemento 70B43DE2 antes do XOR final. Flash 151.997 B de 212.480 B, RAM 27.258 B de 65.424 B. Estado do core 132 B. Frames estáticos boot 72 B, ready 16 B, CRC 88 B, SysTick 8 B, TIM2 0 B. ovl1 com 92 B de margem antes do FIL. Checks de módulos, overlays e alcance passaram. |
| Controle normal | Em checkout separado, build SNES e STM32 com opção desligada passou. menu, m3nu e igmenu idênticos aos controles upstream. ELF normal não tem símbolos bramdiag. |
| Outros seletores | EMPTY, TWO TEN e ABORT dedicado seguem NOT RUN na UI. Core e replay host congelados. Nenhuma execução de 65816 nem ensaio físico. |

- [Logs, mapas e falha TEN original](../../evidence/WORK-R11)
- [Manifesto compile-only com SHA-256](../../evidence/WORK-R11/compile-only-manifest.tsv)
- [Comparação binária](../../evidence/WORK-R11/linked-tests.log) · [Teste de gate](../../evidence/WORK-R11/host.log)

menu.bin e m3nu.bin são byte a byte iguais, SHA-256 2806dc123b0feea26757a88e727680acc3a9837857b19a9e1d29a5919a24ab47. firmware.stm tem 152.664 bytes e SHA-256 992b7722acfcfbc1e25d929a8ec1a526b0fcf96c5e18cde3e96a9885bc22d8d4. Só fontes, logs e hashes publicados.

## Pendências de liberação

A evidência estática confirma que o caminho após FENCE renderiza localmente e gira, sem novo PARAM, ready poll ou comando. A função de impressão recebe strings ASCII; o cliente não chama BGX flush. NMI/HDMA e vetores upstream permanecem. O wrapper NMI upstream ainda escreve volume MSU em 2006, com feature MSU desabilitada e DAC pausado; o comportamento real do barramento/PPU não foi medido. Falta validação de execução da UI e de timing do CRC, mapper sem readback independente, janela de reset entre última amostra e commit de resposta, watchdog/option bytes no cartucho e orçamento transitivo de stack/IRQ. FENCE SENT é local, não prova de recebimento. Por isso nenhum pacote de instalação ou candidato físico foi publicado.

Revisar fluxo de execução e os gates pendentes antes de B2. Em futura autorização física, usar controle íntegro oficial ou WORK-R03, e restaurar o mesmo conjunto pareado em console desligado. Nenhuma alteração no INBOX, no controle, no FPGA, no cartão ou na branch de produção.
