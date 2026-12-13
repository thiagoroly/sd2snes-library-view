# WORK-R21 · candidato STM32 para revisão

**Somente revisão da coordenação. Aguarde autorização separada para qualquer instalação ou teste.** Identidade pareada `3.0.1-I1B8-01`, upstream v3.0.1. G1/D24 são controles históricos restritos ao FXPAK Pro STM32 em 60 Hz. D24 validou transporte sintético e a restauração foi confirmada pelo proprietário. I1 e o boot desta imagem continuam sem resultado físico.

## Layout para a revisão

O diretório `overlay/sd2snes/` contém firmware STM32, menus, overlays e módulos pareados, o FPGA base da release byte a byte e o índice sintético. `overlay/I1/` contém placeholders de texto com nomes da fixture. **Os placeholders não são ROMs e nunca devem ser executados.** O manifesto valida tamanho e SHA-256 de cada entrada. Os outros arquivos da base devem vir do ZIP oficial preservado em `OFFICIAL.tsv`. Evite arquivos misturados de versões anteriores.

## Sequência para depois de autorização

1. Use o FXPAK Pro STM32 conhecido, em 60 Hz, e um SD secundário descartável. Preserve o cartão principal e quaisquer saves. Mantenha USB e Link desconectados. Antes do candidato, valide o conjunto oficial completo no cartão secundário. Registre boot a frio, browser, SysInfo 3.0.1, capa, uma ROM de controle legítima do proprietário e retorno ao menu.
2. Prepare outra cópia limpa da mesma base oficial no cartão descartável. Sobre ela, aplique o conteúdo de `overlay/` como conjunto. Confira os hashes e o índice de 564 bytes. Nenhuma ROM real entra na fixture I1. Mantenha a cópia oficial de restauração separada.
3. No primeiro boot a frio, avalie primeiro o P0. Confirme que o menu convencional carrega, navega, exibe capa de controle e abre SysInfo. Registre identificação, placa, frequência e eventual mensagem/LED. Se der tela preta ou outro comportamento inesperado, desligue e encerre essa tentativa.
4. Somente após o controle de boot e na mesma configuração, selecione explicitamente **Library I1**, no lugar de Memory test no menu principal do candidato. Esperados Alfa, Aurora, Beta e Cafe, bytes `0264` (612) e CRC de linhas `4DBB7A54`. Fotografe a tela e registre tempo de parede, ID do pacote e contagem de respostas observada. O contador pode variar. `FENCE SENT` descreve a emissão local pelo SNES.
5. Desligue ao concluir, recusar ou travar. Tela preta, ID errado, timeout, títulos/CRC incorretos ou comportamento inesperado encerram o teste. Sem repetição às cegas, reset, hotplug, retorno ao browser ou lançamento de ROM dentro de I1.
6. Com o console desligado, restaure o conjunto oficial completo e verifique a volta do firmware ativo no SysInfo. O fato de trocar os arquivos no SD não comprova atualização do MCU. Repita browser, capa, ROM de controle e retorno. Se a identidade ou o comportamento oficial não voltarem, registre a primeira falha e interrompa.

Referência da base oficial disponível em https://github.com/ludufre/sd2snes/releases/tag/v3.0.1 .
