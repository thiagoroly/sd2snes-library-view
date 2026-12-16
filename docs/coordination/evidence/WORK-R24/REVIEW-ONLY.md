# WORK-R24 · diagnóstico I2 para revisão da coordenação

**Sem autorização para instalar ou testar em hardware.** G2 aberto. O resultado físico de I1 não vale para este pacote. Revisão restrita ao FXPAK Pro STM32, 60 Hz, sem USB ou Link. Par 3.0.1-I2D4-24, build 9934F3E6, menu CRC32 EBCA7C2D. Código e testes em https://github.com/thiagoroly/sd2snes-library-view/commit/0dc087c4fa75feec426c385ac83a59cb9869cf33 .

O ZIP é um complemento da [release oficial v3.0.1](https://github.com/ludufre/sd2snes/releases/tag/v3.0.1). MANIFEST.tsv cobre todo o conteúdo de overlay/. OFFICIAL.tsv identifica o ZIP original, os equivalentes oficiais e os bitstreams. O FPGA base e igmenu.bin são idênticos aos da release. Os seis .sfc de I1/ são textos sintéticos de 36 bytes, **NÃO SÃO ROMs**. Nunca os execute. O índice sintético de 564 bytes substitui library.idx somente no ambiente descartável.

## Roteiro condicionado a autorização posterior

1. Preserve o cartão principal e os saves. Prepare uma base oficial completa em SD secundário descartável e outra cópia oficial para restauração. Confira a placa STM32. Valide boot a frio, navegador, SysInfo, capa, ROM legítima de controle e retorno na base oficial. Confirme a versão ativa.
2. Para o controle use inglês, tema e fonte internos sem remoção de contornos ou antialiasing, sem inicialização automática, tour 3.0.1 já concluído ou recusado, ask_clock_on_boot desligado. Use capas desligadas na passagem I2. Sem tema externo, música, superfícies de depuração ou serviços remotos. A admissão pode terminar em bloqueio se as condições de retorno não forem atendidas.
3. Apenas com a autorização e o console desligado, aplique o conteúdo completo de overlay/ sobre a cópia descartável validada. Verifique cada tamanho e SHA-256. Não misture builds nem troque só o menu. Valide primeiro P0, boot a frio, navegador e SysInfo normal. O SysInfo comum mostra 3.0.1 e sozinho não prova a ativação do par. Não use Memory test nesse candidato, sua posição experimental agora é Library I2.
4. No navegador pressione X, selecione Library I2 e confirme com A. Esperados Alfa, Aurora, Beta, Cafe. Não há lançamento. Registre vídeo da seleção à primeira lista. Verifique navegação, Y para fotografar os tempos e Y para voltar. Ticks hexadecimais nominais de 10 ms, FFFFFFFF indica valor indisponível. OPEN exclui espera do usuário. RENDER inclui sincronização e comunicação.
5. B solicita fechamento e retorno controlado por reset à raiz. Aguarde o navegador, confira SysInfo e não repita a entrada sem autorização específica. Registre a primeira divergência. B durante BUSY aguarda o encerramento seguro.
6. Pare diante de tela preta, mensagem de recusa, travamento, reinício inesperado, falha de overlay, lista incorreta, perda de controle ou falha de retorno. Sem reset manual, troca a quente ou repetição às cegas. Desligue e preserve evidências. Ao terminar, restaure o conjunto oficial completo com o console desligado e valide de novo boot, firmware ativo, SysInfo, navegador, capa, ROM de controle e retorno. A simples cópia não atesta qual MCU está ativo. Interrompa se a restauração falhar.

## Diagnóstico D4

A causa física da tela preta do R23 permanece desconhecida. Este ZIP serve para revisão. R21 e R23 permanecem arquivados. Não reutilize componentes deles. Em eventual ensaio autorizado, filme continuamente desde antes de A. Registre perfil e configurações, instante e última linha legível. Em qualquer L diferente de 00, fotografe e pare. Se nenhuma linha aparecer, registre também se o último quadro foi nativo ou preto. Não aguarde indefinidamente. Limite operacional proposto de 90 s sem mudança de fase ou 120 s totais até a lista, mesmo se T variar. Interrompa imediatamente em preto persistente. Não envie comandos após falha.

Exemplo observado no emulador com tour pendente — `24 C02 P03 L06 M25 T004B`. Tudo em hexadecimal. C mostra a última fase concluída, P a fase pendente, L o motivo local, M a indicação negativa validada do MCU. M00 significa ausência de indicação, nunca sucesso. T acumula latches de VBlank observados desde a entrada, módulo 65536, com atualização a cada 16 durante esperas e nas transições. Pode subcontar. Não use como relógio de parede nem como ticks de 10 ms do diagnóstico Y.

| P | Operação |
|---|---|
| 01 | Pré-condições nativas |
| 02 | FM e reposição C3–C6 |
| 03 | Desafio, SysInfo, verificação e marcador SI2 |
| 04 | Saída SI2 e espera de RDY |
| 05 / 06 | HELLO / CAP |
| 07 / 08 | Leitura e validação da página / primeira renderização |
| 09 | Após primeira página, apenas em falha |

| Campo | Interpretação |
|---|---|
| L01 / 02 / 03 | Capa pendente / canal ocupado / assinatura FM ausente ou incompatível |
| L04 / 05 | Limite FM / estado de entrada SI2 inválido em P03 ou saída sem RDY em P04 |
| L06 / 07 / 0F | Recusa comunicada / nenhuma prova SI2 válida no limite / sandbox bloqueado |
| L10 / 11 / 12 | Falha do cliente, inclusive sincronização de vídeo / limite de resposta / canal ocupado ao emitir |
| M11 / 12 / 13 / 14 / 15 | Desafio ausente / serial divergente / limpeza falhou / expirou / geração inválida |
| M21 / 22 / 23 / 24 | Tema externo / fonte externa / contorno OFF / antialias OFF |
| M25 / 26 | Onboarding menor que 5 / ask_clock_on_boot com rtc_valid |
| M30 / 31 / 32 | SI2 indisponível / prazo SI2 atingido / prazo com flags bloqueantes |
| M41 / 42 / 43 | Pré-condições de exclusividade / drenagem SD / verificação das regiões falhou |

M44 é interno se CMD mudar após a prova. O firmware não publica fora do CMD 03. Após selo não há canal extra para causas internas. Um terminal não permite B. A restauração requer desligar, remover todo o complemento inclusive índice e I1 de teste, recolocar o conjunto oficial íntegro e confirmar a imagem ativa e as verificações do passo 6. Não sobrescreva os arquivos e saves do proprietário.
