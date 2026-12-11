# D24B8-06 — Revisão da coordenação

**REVIEW ONLY — SEM AUTORIZAÇÃO B2 PARA INSTALAR OU EXECUTAR EM HARDWARE.**

Este ZIP é um overlay para STM32, e depende de uma cópia íntegra do pacote oficial v3.0.1. Não é uma imagem completa de cartão. O arquivo FPGA mantido da release e o ZIP de base estão identificados em prerequisite-verified.tsv. Arquivos do overlay estão em MANIFEST.tsv com tamanho e SHA-256. Preserve o cartão principal, configuração e saves. Use a identidade pareada 3.0.1-D24B8-06. Não misture o menu e o firmware com partes de D19, D20, D21, R03 ou da release original. O D24 exibe somente a interface de diagnóstico.

## Roteiro para revisão e eventual autorização B2

1. Após autorização B2 explícita, use o FXPAK Pro STM32 de controle G1 em 60 Hz, cartão secundário descartável e nenhum save ou arquivo pessoal. USB e Link ficam desconectados. Faça o controle oficial intacto com partida a frio, browser, SysInfo e carregamento da ROM de controle.
2. Desligue o console. Em uma cópia separada da release oficial verificável, sobreponha a pasta sd2snes do overlay. Preserve as FPGAs oficiais. Confira todos os hashes do manifesto no cartão e o hash do fpga_base.bi3. Não faça esse procedimento em Mk.II ou MK3 LPC.
3. No primeiro boot frio, fotografe o ID da interface. Selecione A para Golden. Registre PRIMEIRO PAYLOAD/CLOSE, frames observados, replies, enviados, bytes e qualquer erro. Esperados 042DCA50 / 04D41117, 145 replies, 146 enviados e 786 bytes lógicos (0091 / 0092 / 0312 em hexadecimal). FENCE SENT significa emissão pelo SNES. Desligue ao finalizar, recusar ou travar. Sem reset, reinjeção de hotplug ou teste de concorrência.
4. Somente se Golden fechar conforme o esperado, inicie outro boot frio para X/TEN. Esperados B753169D / 215A7A76, 211 replies, 212 enviados e 1.498 bytes lógicos (00D3 / 00D4 / 05DA em hexadecimal). Registre os mesmos campos e desligue. WRAP e os seletores adicionais permanecem NOT RUN.
5. Para rollback, desligue o console e volte ao cartão intacto ou restaure toda a pasta sd2snes do controle oficial, inclusive firmware, menus, módulos e overlays pareados. Faça um boot frio e confirme que a versão do MCU ativo voltou à oficial, o browser, o SysInfo e o início e saída da ROM de controle. Se houver divergência, desligue e encaminhe o registro. Nunca substitua só o menu ou só o MCU durante rollback.
