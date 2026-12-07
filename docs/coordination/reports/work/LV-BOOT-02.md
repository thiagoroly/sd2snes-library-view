# LV-BOOT-02 · Upstream v3.0.1 e coordenação Git

## Resultado

As releases upstream distribuem menus de até 448 KiB com o mesmo mapper 7. A correção anunciada para SD lento está no commit `070ceb0f1874d61369b34284737a8b4d783fedbf`, contido em v3.0 e v3.0.1. O commit resolve duas falhas independentes: timeout do handshake após RESET e boot de imagem parcialmente lida. A regressão do Stage 8 ainda aguarda hardware. O H1 continua sendo o primeiro teste físico.

## Evidência dos pacotes

Downloads dos assets de release, leitura direta em ZIP e comparação binária de m3nu.bin e menu.bin. O par é idêntico em todas as cinco versões. A planilha TSV guarda os hashes do ZIP e do m3nu.bin, o campo de tamanho no header em FFD7 e contagem de bytes diferentes de FF por banco.

| Release | Commit da tag | m3nu.bin | Campo FFD7 | SHA-256 |
| --- | --- | ---: | --- | --- |
| 2.15 | a99fe170 | 131072 | 07 | `4dd42fef8715b753608d81f91e5bcf1edaf0ddd608f2c9fae59e41701e9b72e3` |
| 2.16 | b4991ef1 | 196608 | 08 | `e0e799288b5c8d17461dd7cffcb3f24a1ef9f5ff4096f92f2180b47b57d11c76` |
| 2.19 | 6867510a | 262144 | 08 | `1751be3dcf00748c43a9db56c93cce5d2f7cfca28e4174f6b6ad50a471c31248` |
| 3.0 | 3b3169a4 | 458752 | 09 | `d1b59290a4d3ffa3b9637119e67e8a5b1225a70ae7e657b7484589c6728b6436` |
| 3.0.1 | 3f61965f | 458752 | 09 | `067f6564471620815af370330b94aca3c6fc6f8af96fa663c91e127499c06c2f` |

O campo HiROM arredonda as imagens de três e sete bancos para a potência de dois seguinte. O stream usa o comprimento real. A diferença 3.0 → 3.0.1 inclui a correção da linha fantasma em raiz vazia (`926bc924`), detecção USB STM32 sem VBUS (`c743003a`) e bump de versão.

[Verificador](../../evidence/LV-BOOT-02/inspect-menus.py) · [Manifesto TSV](../../evidence/LV-BOOT-02/menu-release.tsv)

## Linkedição e bancos

O upstream manteve snescom/sneslink e a separação física de igmenu.bin. O commit `0ac3c40d8d20c70fef9195ab039fbc93e310f088` introduziu o terceiro banco, a validação `bankcheck.py`, o pool residente em C2, diretório em DB e shell in-game em C8. O gerador de idiomas mais recente separa strings C2 da tabela de dispatch C1, deixando neutros em C0. Há dicionários adicionais para russo, neerlandês e idiomas CJK, com dados de glifos em C1. O Makefile empacota onboarding separadamente. Em 3.0.1, `c4fill.py` normaliza o padding para a verificação do limite em C4:7000. Os overlays MCU de cartão `ovl*.bin` constituem outra camada e precisam corresponder ao build da firmware.

| Bancos | 2.15 | 2.16 / 2.19 | 3.0 / 3.0.1 |
| --- | --- | --- | --- |
| C0–C1 | Menu e traduções | Menu, tabelas e depois glifos CJK | Código, tabelas e glifos |
| C2 | Diretório no menu, shell in-game em jogo | Pool multilíngue residente | Pool multilíngue residente |
| C3 | Strings do diretório ou tiles do manual | Manual em 2.16. File manager e manual compartilham C3 em 2.19 | File manager ou manual, com restaging |
| C4 | Scratch do manual | Scratch do manual | Link e strings abaixo de C4:7000. Tilemaps e paletas do manual a partir dali |
| C5–C6 | Tiles do manual | Tiles do manual | C5 código auxiliar. C6 strings do Link, pesquisa do índice e Link Play. Manual 2x empresta os bancos e o firmware os recarrega mediante gates e magics |
| C7 | Área temporária do menu/manual | Parte final do manual 2x | Parte final do manual 2x, além do fim físico da imagem C6:FFFF |
| C8 | Teto do staging de diretório | Shell in-game. Diretório em DB, strings DC–DF | Shell in-game. Diretório em DB, strings DC–DF |
| C9 | Covers | Covers | Covers |
| CA–CB | Tiles e tilemap GameInfo | GameInfo com evolução CJK | GameInfo, extensão CJK em CB:C000 |
| CC–CF | SFX | SFX | SFX compartilha a janela por fase com outros usos, como Link Play. Tour tem janela própria para SFX |

Stage 8 coloca tabela da Library em C8 e strings em C3–C7. Em v3.0.1 esses endereços colidem com shell in-game, código residente, strings e manual. O scratch de grupos em CA também divide o banco com GameInfo. A migração precisaria atribuir memória e ciclo de vida novos a essas estruturas.

## Correção de boot e vínculo com Stage 8

`070ceb0f` altera:

- `snes/main.a65` repete a espera por `SNES_CMD == 0x55` até 16 vezes, cerca de 5 s. A espera única anterior durava cerca de 0,3 s e podia cair em `emu_mode` no hardware, deixando logo/lista vazia ou uma apresentação indistinguível de boot travado.
- `src/main.c` adianta a consulta ao autoboot para antes de liberar RESET. A checagem do CIC e o sentinela ainda participam do handoff. Reload comum mantém RESET assertado durante o streaming. O handoff do tour em WRAM é uma exceção deliberada.
- `src/memory.c` informa erro de leitura ou posição abaixo de EOF via `load_stream_res`. O caller de menu repete a carga segurando RESET e atende USB/CLI. O indicador mede o progresso FatFs. A integridade dos bytes em PSRAM ainda exige readback.
- `src/netblk.c` republica o cabeçalho fixo do Link ao recarregar. Essa parte depende de infraestrutura fora do Stage 8.

A implementação MK3 de 3.0.1 continua usando o caminho `load_rom` e configura `set_rom_mask(0x3fffff)` e `set_mapper(0x7)`. A expressão de endereço no ramo 111 de `verilog/sd2snes_base/address.v` permanece `(SNES_ADDR[22:0] & ROM_MASK) + 0xC00000` para a janela de leitura do menu. Alterações de outros mappers do FPGA base não modificam essa expressão.

**Inferência.** Há duas falhas candidatas aplicáveis à base custom. A chamada `cfg_is_autoboot_enabled` acontece depois de liberar RESET, antes da publicação de ready. O loader também pode liberar RESET após erro no stream. A transferência dos 128 KiB adicionais acontece antes do handoff no cold boot, portanto o tamanho, sozinho, não explica o timeout pós-RESET. Um C2 incompleto pode corromper a consulta do texto Loading, e um problema de ABI pode aparecer no primeiro READDIR. O sintoma relatado ainda não identifica qual fase falha.

**Backport candidato.** Portar pontualmente a espera SNES e o adiantamento de autoboot, e avaliar o tratamento de erro/EOF e a ordem do RESET em mudanças independentes. Adaptar ao contrato da base 2.15, sem importar as dependências de onboarding/Link. O guardião de bancos e as asserções do mapa são candidatos independentes. Nenhum backport foi implementado.

[Diff de boot](../../evidence/LV-BOOT-02/070ceb0f-boot.diff)

## Web Manager e impacto de migração

O commit firmware `825c7728` e o Manager `3617513` implementam namespace por sistema no layout de dois caracteres. O Manager escolhe o layout pela versão do cartão. SNES continua em `<raiz>/<bucket>/<sidecar>`. Sistemas como Game Boy, NES, SMS, Atari 2600 e Sufami Turbo ganham segmentos `sgb`, `nes`, `sms`, `a26`, `sft`. O stem da ROM governa a localização de saves, states, info e cheats. O Manager inspecionado é `ludufre/sd2snes-manager@49f0b5fa`. O contrato ROM index mais recente foi verificado pela especificação do firmware, `src/romidx_fmt.h`, e não foi testado com uma implantação do Manager.

| Área | Conflito ou verificação |
| --- | --- |
| library.idx | O upstream usa `romindex.rix` mais partes numeradas de 512 bytes por setor, geração e publicação do master por último. Indexa diretórios e nomes. `library.idx` guarda grupos, versões e metadados editoriais. Arquivos podem coexistir, mas seus formatos, comandos, buffers e semântica não são intercambiáveis. |
| Metadados, covers, GameInfo | Validar stem e namespace por plataforma, covers e vídeo, extensão CJK em CB:C000, ABI de tela e leitura por caminho real. CA fica compartilhado pelo custom com scratch dos grupos. Evitar inserir scratch sem um mapa por fase. |
| IPS/BPS | Continuam junto às ROMs e sujeitos à regra de associação pelo nome. Validar múltiplos patches, sufixos, shadowing, paths resolvidos pela Library e fluxo cloud separado. O scratch IPS em DA e a lista MSU em DA:8000 exigem respeitar o novo mapa junto de DB. |
| MSU-1 | O upstream trata pastas como jogos, consulta assets pelo caminho da ROM, permite selecionar packs e tem mudanças de streaming de arquivos fragmentados. Preservar diretório e basename reais, seleção de pack e sidecars PCM/MSU. |
| Binários do cartão | Menu, MCU, shell, core base e overlays devem ser promovidos em conjunto para validar o upstream. Testes cruzados pedem hipóteses explícitas de ABI. |

**Esforço estimado, sem implementação.** Um backport de boot focalizado mais instrumentação representa 1–3 dias de engenharia, além da disponibilidade do hardware. Uma migração completa representa 10–20 dias úteis de engenharia mais ciclos físicos. O intervalo cobre reconciliar mapa e ABI, portar Library e Manager, verificar persistência e regressões e fechar o empacotamento. O risco é alto nos contratos SNES/MCU, overlays, alocação de PSRAM e organização de sidecars. Separar o diagnóstico P0 da migração e usar o build upstream íntegro como controle futuro reduz as variáveis.

## Experimento físico

O H1 original foi preservado como ZIP. O hash da imagem extraída foi verificado em `b894be2dca2da060caec52fa43cf2a9e860ef739729e00374d083d7fb0cd7858`. O [ZIP original](../../evidence/LV-BOOT-01/sd2snes-H1-m3nu-256KiB.zip) está preservado e a cópia do proprietário foi localizada. O [procedimento de teste e restauração](../../evidence/LV-BOOT-01/TESTE-H1.md) troca somente o m3nu.bin, com IM3/STM custom conhecidos e menu.bin/igmenu.bin oficiais.

H1 testa se o tamanho físico basta para falhar. Se H1 abrir, o próximo experimento proposto é um A/B do Stage 8 com MCU idêntico e menu derivado do mesmo binário, alterando apenas a política de espera pelo 0x55. Antes de tentar concluir pela tela, capturar via UART o início/fim do streaming, bytes lidos, status, RESET e publicação de ready. Quando houver short read, preservar o dado e comparar readback de C0–C3. Telas distintas para timeout e falha de READDIR ou pontos de parada inequívocos permitem separar falhas com o mesmo sintoma. Produzir essa variante em missão própria, após confirmar os hashes dos binários usados no cartucho.

## Publicação e limites

Commits documentais preparados em worktree isolado sobre o HEAD remoto `333d3ea04d1910ee622c1f0f5f774f1ab10535b6`. O conector GitHub retorna HTTP 403, Resource not accessible by integration, ao criar a ref. Git CLI está sem credencial e a página do navegador está desconectada. O bundle preserva a branch local enquanto o acesso de escrita não está disponível. Documentos operacionais foram recuperados integralmente como texto e verificados por inspeção e busca por credenciais, chaves privadas, e-mails e paths pessoais não parametrizados.

Nenhuma alteração na implementação ou regravação de histórico. Evidência da investigação corresponde a assets oficiais e inspeção estática da tag e dos commits. Nenhum build novo de 3.0.1, síntese FPGA, teste do Manager em cartão ou resultado físico foi realizado nesta missão.
