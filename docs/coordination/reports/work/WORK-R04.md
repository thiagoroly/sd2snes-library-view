# WORK-R04 · Auditoria binária e testes host

**Estado proposto: DONE. G1 NOT RUN. G2 aberto.** Snapshot R05 `b03b70476d6e4afcac9aeb9880ed2306c78cfef7`, evidências R06 até `c0f4031c99c6d08164fe18e5a72c8d30f5e115c3`. Upstream `3f61965fcf2ba3dd934c91750264dbacec7ab8fd`, históricos FW `333d3ea04d1910ee622c1f0f5f774f1ab10535b6` e Manager `e58721095f7b47174c6fe22f1830193bec2c19ea`. R05 preservado, sem build de firmware, FPGA, cartão ou merge.

## Binários existentes

| Verificação | Resultado |
| --- | --- |
| ZIPs | Oficial SHA-256 `be4befb7285d021d385e75fe439a511d3021b8536190b47b26dfae63a63e6478`, rebuild `5511d57e8b6e36593ec54dd0f6ca39681ab83adf2096d21921f0dc607a5356a7`. Cada par menu.bin/m3nu.bin é idêntico internamente, com 458752 bytes. |
| FFD7 | O IPS preservado escreve 08 em C0FFD7. Ambos os ZIPs trazem 09 e o mesmo bloco FF00–FFFF. O log do linker registra a correção de tamanho (449276 B ligados); snescom 1.8.1.1, link.cc:199–217, escreve RomSizeSmallPow antes do checksum. H-HDR confirmada para o rebuild. Binário pré-padding do menu e ZIP intermediário oficial indisponíveis. |
| C3 | memtestscr.o65 inicia em C3:FC1C e tem texto de 0x29C bytes, até C3:FEB7 inclusive. O delta começa em C3:FF00 após o objeto. Release tem EXT1 naquele offset e dois JML para trampolins C3:FF10/FF30. Estes testam o magic em C4:0000/0002 e saltam para C4:D900/D904. |
| C4 | C4END A5 5A C4 aparece uma vez em C4:6E1F em ambos. Tail a partir de C4:6E27. A partir de C4:7000 há 9514 bytes não FF na release e zero no rebuild. C4:D900 contém JML e fluxo 65816. |
| Delta | 9581 bytes entre 0x3FF00 e 0x4FEAF, 67 em C3 e 9514 em C4. C0–C2 e C5–C6 idênticos. |
| bankcheck | Cópias preservaram hash antes/depois. Rebuild exit 0. Release exit 1, primeira ocorrência em C4:D900 acima de C4:7000. Sem c4fill sobre originais. |

**Hipótese de mero padding refutada.** Há código executável e dados adicionais no tail da release. A proveniência de EXT1 e o comportamento de seus pontos de entrada com restaging/manual continuam abertos. O resultado do bankcheck não demonstra falha em hardware. Preserve oficial e rebuild como controles separados no G1.

[Inventário ZIP, dumps, SHA por banco e runs](../../evidence/WORK-R04/binary-audit.log) · [bankcheck](../../evidence/WORK-R04/bankcheck.log) · [Intermediários](../../evidence/WORK-R04/intermediates.log) · [Script](../../evidence/WORK-R04/audit.py)

## Marcador Manager

O texto completo `fw ver.: 3.0.1` existe em IM3/STM oficiais nos offsets 0x26DDA/0x25821 e no rebuild em 0x26C66/0x25665. O IMG oficial tem literal solto 3.0.1, sem o prefixo de marcador. IMG não está no ZIP rebuild MK3. O teste executou funções publicadas do Manager 1.37.0 `49f0b5fa08862bed50af70062a7ebc52005be988` com filesystem virtual de leitura. IM3/STM retornaram **official → legacy**. IMG sozinho retornou unknown → fallback legacy sem layout observado. A dependência de comparação foi substituída por stub que falha se chamado e ficou fora dos ramos testados. Nenhum marcador externo de versão ou captura de cartão instalado disponível. A identificação descreve o arquivo, não o MCU em execução. C4END e library.dirty têm funções separadas.

[Log](../../evidence/WORK-R04/marker.log) · [Script](../../evidence/WORK-R04/test-marker.mjs)

## Host

- Node 24.22.3 executou os dez arquivos completos publicados em R03–R05, todos exit 0. **LM-R04 group-sidecar passou 87 checks**, incluindo abertura, CRC, paginação reversa, permutação e casos sintéticos 1k/16k. São testes dos autores reexecutados independentemente. [Comandos, hashes e log Node](../../evidence/WORK-R04/node.log)
- GCC 14.2 compilou **76 asserções C/i65** e o FW-R06 sob ASan/UBSan, **315 checks passaram**. Os oito requests publicados UI-R06 passaram o validador C, com contraprovas de tag, comprimento e reserved. Req foi decodificado dos próprios vetores para passar ao validador. Isso evidencia integração de requests no host, sem oráculo independente de decodificação, cobertura de replies ou prova física de mailbox. [Log](../../evidence/WORK-R04/wire.log) · [Executor](../../evidence/WORK-R04/test-wire.py)
- LM-R06 publicado passou **122 checks** sob ASan/UBSan, com G00/G01, truncamentos e statuses. Fixture adicional confirmou a lacuna já relatada pelo LM: título vazio em offset não zero passa OPEN. [Log](../../evidence/WORK-R04/lm-r06.log) · [Fixture](../../evidence/WORK-R04/lm-extra.c)
- Probes próprios reproduziram **9 PASS/9 GAP de UQ-R05** no R04, com os arquivos reais. R05 rejeitou enum inválido, count negativo/fracionário, flags PICK em página, transplante por limite e publicação após handoff. Aceitou next textual no modelo FW, cursor superior a u32 e descrição de 81 caracteres no modelo UI frente ao perfil compacto de 80 bytes. LM-R04 rejeitou duplicata com CRC recalculado, mas aceitou limites 0, -1 e 33 em sidecarReleases. [Log independente](../../evidence/WORK-R04/adversarial.log) · [Probes](../../evidence/WORK-R04/adversarial.mjs)
- Codec histórico TS rodou com Node transform-types e leitor C histórico sob ASan/UBSan com mock FatFs. Golden abre e lê em C. Sentinel corrompido é rejeitado pelo TS e aceito pelo C; offset interno é aceito pelos dois; kind inválido é rejeitado em TS e só na leitura do record C; UINT32_MAX no count foi rejeitado por ambos. C devolve sucesso com string truncada quando o buffer é curto. Identifica diferença entre comportamento histórico e contrato candidato, sem prova de equivalência FAT ou comparador. [Log](../../evidence/WORK-R04/history.log) · [Executor](../../evidence/WORK-R04/test-history.sh)

ASan de memória e UBSan ativos; detecção de vazamentos desativada por ptrace. Contagens não são somáveis como cobertura de firmware. Para COORD: registrar EXT1 como diferença executável antes de G1, rastrear a origem da extensão oficial e devolver os gaps de contrato aos responsáveis. O G1 físico e o aceite G2 continuam necessários para port integrado.
