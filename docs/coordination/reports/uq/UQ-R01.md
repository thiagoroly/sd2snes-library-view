# UQ-R01 — Inventário e QA (2026-12-07)
Estado: BLOCKED (proveniência individual Stages 1–6 e validação física pendentes; análise estática e plano entregues). Sem código, merge ou alteração de INBOX.
## Referências fixadas
Coordenação inicial 062be59c0aa6bc07fa123cb0cecb599b71cb6383; firmware histórico 333d3ea04d1910ee622c1f0f5f774f1ab10535b6; Manager e58721095f7b47174c6fe22f1830193bec2c19ea. AGENTS.md e QUICK_SETUP_WINDOWS.md ausentes no histórico conforme consulta anterior.
Upstream ludufre/sd2snes, commits resolvidos via API (tag 2.15 anotada ad898280c55264b2b87402c01cc3805fb4c65f44, alvo direto):
| tag | commit | mudança relevante (notas oficiais) |
|---|---|---|
|v1.11.2-br-v2.15|a99fe1702ffbaacfe8ae9018da8e581beb0703c4|base histórica|
|v1.11.2-br-v2.16|b4991ef1752a6785ac4573ed97b969f71609485e|sidecars por console, SPC7110, FX3, Sufami, trainer, teste RAM, PCM, russo, Atari MK3|
|v1.11.2-br-v2.16.1|e04d3ef63fe16a135a55a4a05ee1b6534f512040|NES MK3, fontes, datas|
|v1.11.2-br-v2.16.2|683627d948f2488bf8784e5c18347a1079160a15|MSU pastas como jogo, cover, exclusão de sidecars, workaround DMA/HDMA S-CPU v1|
|v1.11.2-br-v2.16.3|e755d2074d22c237f2baa822eb1f225f5632235c|guides in-game, navegação GameInfo por pastas MSU|
|v1.11.2-br-v2.16.4|036a8c5dd8290895c4ca9a067e8009f724d89ca8|editor cheats, correções SMRPG por placa e Star Ocean|
|v1.11.2-br-v2.17|502680a381a98d9a57af1b76269a922945b9efcd|GBC MK3 experimental, tour, novos cartuchos, ícones, novos defaults reset/hook|
|v1.11.2-br-v2.18|f4e8f72f7b900e7d73638a5d945bce62b2fdc359|file manager, saves por slot, opções por jogo, GameInfo CRC32, idiomas e NSF (notas reproduzidas em 2.18.1)|
|v1.11.2-br-v2.18.1|3a5608cf597b64fb6ab1c99a53aa5a1759eedf6a|corrige Settings e NSF|
|v1.11.2-br-v2.19|6867510aba14693543577a87fa161595e1422b42|temas/fontes animadas, SD mais rápido, Atari MK2, correção linkedição boot, falha explícita de escrita e patch sem overlay|
|v3.0|3b3169a4eec19a0a68b6e1393c7a2132754eb18d|Link, busca via Link, NES/GBC MK2, FDS experimental, intro, seletor MSU, nomes acentuados, saves seguros, correção boot SD lento|
|v3.0.1|3f61965fcf2ba3dd934c91750264dbacec7ab8fd|USB STM32 Link sem VBUS e linha lixo em cartão vazio|
Fontes primárias: https://github.com/ludufre/sd2snes/releases (cada tag acima em /releases/tag/<tag>); https://github.com/ludufre/sd2snes/releases/tag/v3.0.1 publicado 2026-12-07 03:36:48 UTC. Asset sd2snes_firmware_v3.0.1.zip 10154099 bytes, SHA256 anunciado be4befb7285d021d385e75fe439a511d3021b8536190b47b26dfae63a63e6478; não baixado/verificado localmente. Notas 3.0 exigem conjunto completo de overlays, e 2.16 exige Organize para layout por console. Não reorganizar cartão original sem cópia.
## Inventário histórico auditável
Histórico remoto contém baseline agregada 6078339c67a5f524a42bec1bb3b9c75bc1429799, Stage8 212c40e2a0dcf1c11a3c171463a5e6a8c0f6b2c0, filesel-branchfix d15cd08c1e331016f6e1270aa34f38f8917e5e35, GCC10 fix 0fc551d77578cd2123f635aee1a796369038337e e HEAD acima. Diretório patch contém apenas sd2snes-library-stage7-filesel-asmfix.patch e sd2snes-stage8-complete-menu-256k.patch. Stages 1,2,3,4,5,6: individualmente NÃO atribuíveis com segurança pela história remota agregada; recuperar manifests/patches originais via WORK-R03. Não inventar correspondência ordinal. Inventário funcional cumulativo 1–8 a seguir; linhas referem-se aos HEADs fixados.
| função | evidência | decisão proposta |
|---|---|---|
| índice offline | src/library_index.c:24–167 (open/status, records, strings, path exists, dirty) ; Manager web/src/app/core/library-index.ts e .spec.ts (existência confirmada) | manter conceito, adaptar contrato com LM |
| agrupamento/release preferida | src/library_view.c:71,262,379–403,432,537 | adaptar; manter semântica |
| busca local de título | src/library_view.c:50; snes/filesel.a65:511–581; library_view.h:9 | manter offline, avaliar reutilização de UI upstream, não depender do Link |
| ordenação multichave e preferências | src/library_view.c:129–210; src/main.c:269–308; snes/menudata.a65:409+ | adaptar, manter semântica |
| listagem virtual e versões | src/main.c:312–363; src/library_view.c:210,432,537 | adaptar ao browser novo, resolver caminho real |
| metadado destacado | src/main.c:376–429; snes/filesel.a65:213–342 | adaptar; preservar GameInfo oficial |
| Stage7 correção assembly | patch/sd2snes-library-stage7-filesel-asmfix.patch, hunks filesel 290,323,2392,3864,3953,4057,4089; Manager patch/sd2snes-manager-stage7-testfix{,2,3}.patch (nomes verificados) | revisar semântica M/DB, não aplicar patch cegamente; testes Manager a cargo LM |
| Stage8 expansão/menu e relocação | patch/sd2snes-stage8-complete-menu-256k.patch; commit 212c40e...; snes/Makefile,header.a65,memmap.i65,menudata.a65,filesel.a65,utils/build_const.py,manhost.a65,patch.a65; src/memory.h,filetypes.c,igmenu.c/.h,library_view.c,main.c,theme.c | substituir infraestrutura pelo upstream, preservar evidência; investigar aliases e tempos de vida |
| covers, GameInfo, previews, patches, MSU | requisitos PROJECT-STATE; não demonstrado que cada fluxo virtual histórico funciona em hardware | reutilizar upstream e testar paridade; não declarar implementado/validado |
## Auditoria pontual de colisões (não substitui mapas FW/UI)
Histórico snes/memmap.i65:450–452 CMD_LIBRARY_READDIR/VERSIONS/META = 3D/3E/3F. Alvo snes/memmap.i65:1110–1112 e src/snes.h:93–95 atribui os mesmos valores a MEMTEST, PLAY_PCM, PCM_CTL. Bloqueador crítico: copiar dispatcher antigo pode acionar teste que reseta console ou player indevido. Alocar IDs somente após mapa FW.
Histórico src/memory.h:81–82 e snes/memmap.i65:212–213 usa FF0780 (search) e FF0790–FF07FF (meta). Alvo src/memmap.h:301 e snes/memmap.i65:612–622 usa FF0780–FF07BF para resultado persistente MEMTEST. Ambos buffers colidem; não limpar/copiar. Verificar reserva PCM subsequente e assert 670. Histórico CFG_LIBRARY_GROUP_REGIONAL CFG_ADDR+0149 (snes/memmap.i65:605) conflita com CFG_A26_VIDEO_WIDTH no alvo linha 2191; remapear todo bloco 0149–015A mediante inventário.
Histórico ROOT_DIR C80000 (memmap.i65:178), alvo DB0000 (543); src/memmap.h alvo 148–149 teto E00000. Não transportar C8/CA scratch nem relação antiga sem lifetimes. Alvo snes/Makefile:48 MENU_SIZE=458752 (448 KiB), linhas 161–163 padding/bankcheck. Confirma tamanho configurado, não tamanho binário medido. Stage8 256 KiB não é requisito da Library e não deve ser reaplicado.
## Boot: fatos e hipóteses
Fatos relatados PROJECT-STATE: MCU custom + menu oficial funciona; m3nu custom + demais menus oficiais falha; menu oficial + demais menus custom funciona. Não reexecutado. Notas upstream: 2.16 PSRAM física pode revelar defeitos quando menu cresce; 2.16.2 S-CPU v1 DMA/HDMA; 2.19 defeito de linkedição dependente do tamanho de código; 3.0 SD lento. São causas distintas, nenhuma vinculada causalmente ao Stage8. H1 e artefatos dependem WORK-R03. Não misturar binários de versões diferentes como teste de aceitação (apenas diagnóstico controlado se autorizado). 
## Ordem proposta / gates
G0 preservar histórico, artefatos, hashes, toolchain e recuperar stages. G1 baseline 3.0.1 oficial completo em cartão clonado, sem Link e sem índice, testar hardware; build puro separado com manifest SHA e map/bankcheck; comparar ao oficial sem exigir identidade bit a bit se toolchain difere, explicar divergências. G2 revisar contratos FW/UI/LM e reservar comandos, config, buffers, lifetimes e sidecars; asserts e fixture pequena. G3 porta mínima offline leitura índice e listagem virtual opt-in, sem alterar browser; fallback ausente/corrompido. G4 agrupamento, versões, preferências, busca/ordenação; G5 resolver caminhos reais usando lançamento oficial e integrar covers/info/previews/patches/MSU, com regressão após cada incremento. G6 otimização e distribuição completa somente após QA físico. Sem autorização para iniciar port.
## Matriz proposta (todos NOT RUN)
Executar cada linha em MK2 e MK3 (incluindo FXPAK Pro STM32 se disponível), sem Link por padrão, com baseline oficial e candidato em SD clonados; Link opcional teste de coexistência. Registrar revisão console S-CPU v1 quando disponível, cartucho, SD modelo/FS/tamanho, hashes conjunto, config, vídeo, tempos e resultado. N/A somente por limitação oficial comprovada; hardware indisponível = pendente, não PASS.
|ID|teste|aceitação|
|---|---|---|
|B01|10 cold boots por placa/cartão rápido e lento; cartão vazio e cheio; intro presente/ausente; 5 resets|menu íntegro, sem lixo/black screen, tempo medido vs baseline; ausência de Link não bloqueia|
|B02|memory test oficial antes de testar Library, resultado após reload|teste permanece funcional e resultado não sobrescrito pela Library; preservar saves/backups|
|F01|browser raiz, pasta vazia, profunda, acentos, nomes longos, 16K/limite real, paginação|mesma seleção/listagem/retorno do baseline, sem corrupção|
|F02|favoritos, recentes, reset ROM/folder, arquivos não-ROM, copiar/mover/excluir em fixture descartável|paths e sidecars corretos, saves preservados; sem ação destrutiva sobre grupo virtual|
|L01|índice ausente, truncado, versão inválida, offsets inválidos, dirty, ROM ausente|erro legível/fallback browser, sem travar nem alterar ROM|
|L02|grupos multi-região/revisão/hack, preferências, busca vazia/sem resultado, ordenação asc/desc e empates|resultado contra fixture oráculo LM, escolha estável, sem duplicatas indevidas|
|L03|abrir versões, voltar, sair/reentrar, reset durante navegação, Link desligado|estado coerente; seleção real correta; sem dependência Link|
|A01|covers presentes/ausentes, mesmos stems entre consoles, recentes/favoritos, alternar Library/browser|cover do release real, sem lixo/stale tiles|
|A02|GameInfo CRC32, screenshot, clip, guides, próximo/anterior e retorno; preview ausente/corrompido|identidade release, playback e restauração de lista iguais baseline|
|P01|IPS/BPS válido e inválido, sem overlay, patch-aware recentes/favoritos/reset|ROM original intacta, patch correto ou erro explícito, nunca boot silencioso sem patch|
|M01|MSU pasta única/múltiplos ROMs, dois packs, PCM, loop/início, pack ausente|seletor oficial preservado, caminho real, áudio e retorno corretos|
|G01|LoROM/HiROM, DSP, SA1, SuperFX, S-DD1, SPC7110, SGB, NES/GBC/FDS conforme placa|boot/gameplay/hook/RTC conforme baseline e limitações oficiais|
|S01|SRM, slots, savestate onde suportado, reset e desligamento controlado com fixture descartável|sem perda/corrupção, isolamento por release/console|
|C01|teste memória/PCM, configuração Atari, idiomas/tema, Link Search opcional|nenhuma colisão ABI/config e persistência correta|
Aceitação global: todos testes mandatórios aplicáveis PASS no oficial e candidato, nenhum crash/corrupção/perda de saves, sem regressão nova; qualquer falha baseline registrada separadamente e encaminhada. Tempos e teto de degradação precisam decisão COORD após medição, não inventar SLA. Build/emulador não substitui hardware.
## Evidências executadas / limitações
Somente GET API GitHub: refs, releases, histórico, árvore, arquivos textuais e patch; nenhuma compilação, download ZIP, comparação binária, emulação ou teste físico. Linhas acima são referências estáticas, não execução. Changelog é síntese de release notes, não diff exaustivo de todos os commits. Stages 1–6 não individualizados por ausência dos patches no HEAD; WORK-R03 recuperar. FW/UI/LM relatórios ainda não auditados neste ciclo; revisar após publicação. Não alterar INBOX; COORD decide status e autorização.