# WORK-R05 · Reexecução host e auditoria da extensão opcional

**Estado proposto: DONE. G1 NOT RUN e G2 aberto.** Missão do ciclo 08, snapshot R07 em ed838cbab1e90df8ba4a7f57960234499e6470f0, LM-R08 disponível em cd482b93df2a8d47c682c43c404da569ea9dcd4a e FW-R08 em 654aaad77fb8bde43f9b450a6d3fb7393fcedd70. Base da inspeção de fonte v3.0.1 3f61965fcf2ba3dd934c91750264dbacec7ab8fd. Artefatos, histórico e INBOX preservados. Nenhum build integrado, firmware, FPGA, alteração de cartão ou teste físico.

## Execução host

GCC 14.2.0, C11, -Wall -Wextra -Werror -pedantic, ASan e UBSan, sem PIE. Leak detection desativada por ptrace. Node 24.22.3. Os logs incluem comandos, hashes e status. Execução dos arquivos publicados, sem editar os candidatos.

| Arquivo ou grupo | Resultado |
| --- | --- |
| FW-R07 lifecycle-host.c | 37 checks, compile e run exit 0 |
| LM-R07 test.c | 133 checks, compile e run exit 0 |
| LM-R07 contracts.mjs | 23 checks, exit 0 |
| FW-R08 lifecycle-host.c | 40 checks, exit 0 |
| LM-R08 test.c / page-test.c | 104 checks do reader e 103 de paginação, compile e run exit 0 |
| Comparador | 196 pares ordenados do comparador C real do LM-R07 contra oráculo TS independente sobre bytes UTF-8, exit 0 |

Comparador cobre empates ASCII, prefixos, ordem unsigned acima de 0x7F, U+E000 vs U+10000, caracteres suplementares e composição distinta. O TS é uma fixture do contrato candidato, sem integração com comparator/writer de produção. Não mede latência no MCU nem verifica sorting completo, FAT ou disponibilidade de arquivo.

### Contraprovas independentes

- FW-R07 e R08 rejeitam completion atrasada e cursor acima de u32. Ambos ainda aceitam ACQUIRE e RELEASE referindo contexto divergente com ticket/source corretos. O guard de row apenas estrutural aceita path com componente pai; a validação semântica precisa acontecer no fluxo de PICK antes de publicar/usar o caminho.
- FW-R07 aceita que uma completion de TITLES crie stage do tipo PICK. A mesma contraprova em FW-R08 rejeita. Probes registram observado e esperado e saem 0 para manter o inventário completo. Exit 0 do probe não transforma divergências em PASS.
- LM-R07 rejeita título vazio em offset não zero e invalida get após OPEN falho. No limite de buffer de path, devolve LIMIT, escreve somente o NUL inicial e preserva as outras sentinelas. A expectativa inicial de buffer totalmente inalterado foi alinhada ao contrato de limpeza de saída.
- UI/UQ-R08 publicaram relatórios no ref consultado, sem fixture executável adicional ali. Testes são isolados e não fecham o contrato G2.

[Execução R07](../../evidence/WORK-R05/host.log) · [Execução LM-R08](../../evidence/WORK-R05/r08.log) · [Execução FW-R08](../../evidence/WORK-R05/fw-r08.log) · [Comparação C/TS](../../evidence/WORK-R05/probes.log) · [Probes FW-R07](../../evidence/WORK-R05/probe-fw-r07.log) · [Probes FW-R08](../../evidence/WORK-R05/probe-fw-r08.log) · [Probe LM](../../evidence/WORK-R05/probe-lm.log)

## EXT1 nos ZIPs oficiais v3.0 e v3.0.1

Comparei os ZIPs preservados byte a byte, por banco e por região. Em cada ZIP, menu.bin e m3nu.bin coincidem. Os menus completos diferem entre versões, mas **C3:FF00–FFFF e C4:D900–FFFF coincidem byte a byte** nas duas. FMB1, LNK1, LNK5, LNK6, C4END e EXT1 aparecem nos mesmos offsets. SHA-256 do recorte de header/trampolins C3:FF00–FF4F é c1a686623a387b7bfb1e30b95d6597edcdc2d3fdda34fce2b97805cd04ce4ebf. SHA-256 de C4:D900–FFFF é 40c9b42fb3a87d95dcc6e6dfcaa0ce7b1b97a9ebf0b6aaefde396c09095ff12a.

Disassembly limitado dos pontos de entrada, com larguras M/X acompanhadas após REP/SEP e branches decodificados. Nenhum payload extraído para distribuição, copiado ou adaptado.

| Caminho | Observação verificável |
| --- | --- |
| C3:FF04 → FF10 → C4:D900 | Hook público de System Information, após leitura do controle. Trampolim valida LNK1. C4:D900 salta para D908. O prefixo percorre doze bytes a partir de 7E:046A (pad_b em data.map), lê/escreve 7F:FF14/FF15 e limpa flag de controle em determinados ramos. |
| C3:FF08 → FF30 → C4:D904 | Hook público de coldboot. Trampolim valida LNK1. C4:D904 salta para D9DE. O prefixo testa dois words de WRAM em 7F:FF10/FF12, retorna quando não correspondem, ou zera ambos, ajusta DP/DBR e chama DA0F. O trecho chamado não recebeu atribuição funcional. |
| Guarda pública | bootgate.a65:15–17, 42–65 verifica FMB1 e EXT1 antes dos hooks. sysinfo.a65:108 chama o hook após read_pad. memmap.i65:1201–1204 documenta extensão opcional pós-link. |
| Manual/restaging | O manual pode reutilizar C3, incluindo o espaço de EXT1 conforme os dados, e escreve suas áreas C4 acima de C47000 até C4C0FF, abaixo de D900. fileman.c:50–61 lê C3–C6 do mesmo MENU_FILENAME; uma transferência íntegra repõe o EXT1 do pacote correspondente. A função ignora o retorno de psram_stream e as guardas testam magics, sem autenticar todo o tail. Um short read é hipótese de restaging parcial, sem execução em hardware. |

Os prefixos demonstram efeitos em controle/WRAM e um caminho condicional de coldboot. A função completa, as condições de uso e a origem do payload permanecem indeterminadas. Não ativar sequências desconhecidas. O comportamento observado pertence a ambos os pacotes oficiais, e G1 continua com oficial e rebuild em controles separados. Antes de distribuição, a coordenação precisa decidir como tratar a paridade EXT1. Nenhum resultado aqui estabelece causa para a tela preta histórica.

[Inventário SHA por banco e disassembly limitado](../../evidence/WORK-R05/ext.log) · [Auditor read-only](../../evidence/WORK-R05/ext-audit.py)
