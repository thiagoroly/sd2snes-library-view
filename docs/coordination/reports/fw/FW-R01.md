# FW-R01 — MCU/FPGA 3.0.1
Estado: IN_PROGRESS (auditoria parcial publicável; faltam rastreamento físico por placa e identificação do commit exato da correção). 2026-12-07.
## Referências
Upstream v3.0.1 tree SHA 3f61965fcf2ba3dd934c91750264dbacec7ab8fd; v1.11.2-br-v2.15 tree SHA a99fe1702ffbaacfe8ae9018da8e581beb0703c4 (SHAs de árvore, não commits). Histórico feature/library-view HEAD informado em PROJECT-STATE: 333d3ea04d1910ee622c1f0f5f774f1ab10535b6, não reconfirmado. AGENTS.md e QUICK_SETUP_WINDOWS.md ausentes na coordenação (404); protocolo permite prosseguir.
## Boot e transferência
v3.0.1 src/config-mk2:8-36 menu.bin; config-mk3:8-35 e config-mk3-stm32:8-58 m3nu.bin. Mesmo caminho lógico main.c:280-345 chama load_rom(MENU_FILENAME, SRAM_MENU_ADDR, 0); memory.c:1739-1827 abre, identifica, configura FPGA, faz stream. memory.c:384-431 set_mcu_addr(base+romprops.load_address), file_open, seek offset+romprops.offset, ff_sd_offload=1, sd_offload_tgt=0, file_read até EOF; registra erro ou leitura curta em load_stream_res. fpga_spi.c:254-296 endereço 24 bits big endian, aguarda FPGA ready; máscara 24 bits; :322 mapper command. main.c:298-309 repete leitura falha/curta mantendo reset e USB/CLI ativos. Tema/fontes e overlays aplicados antes de liberar SNES (:313-345); :346-409 máscara 0x3fffff, mapper 7, limpa comandos, configura, reset pulse e release salvo handoff onboarding. Histórico main.c:590-638 já usava mesma máscara e mapper, mas sem este guard no call site. Guard de leitura incompleta é correção concreta de boot; não prova a causa histórica. Commit exato e caminho DMA por MCU pendentes.
## Mapper 7
RTL base address.v v2.15:247-255 e v3.0.1:425-435 têm mesma fórmula: se IS_SAVERAM, endereço direto; caso contrário (SNES_ADDR[22:0] & ROM_MASK)+0xC00000. Com máscara 0x3fffff, $00:FFFC -> $C0FFFC; $C2:0000 -> $C20000; $C3:0000 -> $C30000. Janela lógica de 4 MiB, não limite de imagem; $F0-$FF são janela SRAM direta e gravável (v3.0.1 address.v:253-275; memmap.h:301). C0-DF não são automaticamente graváveis pelo SNES. MCU escreve por endereço físico. Não confundir nomes SRAM_ com tecnologia física. Não há evidência de necessidade de alteração RTL para 192/256 KiB. Verificar outros cores e timing físico separadamente.
## Mapa (endereços MCU, intervalos inclusivos; v3.0.1 src/memmap.h:115-168,246-296,510-517)
| Região | v2.15 (memory.h:50-56,83-103) | v3.0.1 | Vida útil |
|---|---|---|---|
| C00000-C1FFFF | menu | menu | residente menu |
| C20000-C2FFFF | ponteiros dir / igmenu | terceiro banco menu | não alocar |
| C30000-C7FFFF | strings / manual | manual tiles/map/pal/shellsave | conforme modo; não livre |
| C80000-C8FFFF | DB | igmenu | staging in-game |
| C90000-C9FFFF | cover | cover | preview |
| CA0000-CBFFFF | GameInfo | GameInfo, CJK CBC000 | preview/FMVs |
| CC0000-CFFFFF | SFX | SFX pool 256 KiB | menu; onboarding ocupa e move SFX a D7 |
| D00000-DAFFFF | cheats/patch | cheats/patch, lang, MSU list DA8000, onboarding D0-D6/D7-DA | time-shared |
| DB0000-DBFFFF | não determinado | directory pointers | menu e preservado durante jogo |
| DC0000-DFFFFF | não determinado | directory strings | até E00000 exclusivo |
| BDF000-BFFFFF | não determinado | MCU dirindex 0x21000 | invalidado em load_rom/memtest |
| ACF000-BDEFFF | não determinado | NSF backing 0x110000 | menu, PCM abaixo |
| E00000+ | save | save e janelas compartilhadas | jogo |
Onboarding pode ocupar C0-CF inteiro; não inferir área livre. main.c:83-115 explica deslocamento DB/DC-DF e contagem autoritativa BRAM, não scan de tabela recém escrita. module.h:7-10 módulos tomam ptrcache MCU 8 KiB e module_gate libera antes de sort; main.c:471 chama gate. Não reservar cache persistente ali.
## Colisões concretas da portabilidade
Histórico custom src/memory.h blob 04cf8d604fd9c35be187170e66612952e6ba3ffa linhas 50-60: ponteiros C8, strings C3-C7, grupos CA. C8 agora igmenu; C3 é quarto banco se imagem realmente 256 KiB (sobreposição potencial a verificar no binário/linker e ordem de writes); C3-C7 manual; CA grupos alias GameInfo. Histórico custom FF0780..FF078F busca e FF0790..FF07FF metadados (memory.h:~80) colidem diretamente com v3.0.1 memmap.h:301-303 memtest FF0780-BF, PCM FF07C0-DF, shadow E0-E1, pad E2-E5, experimental E6-E7, onboarding E8-E9, overlay EA-F3, experimental kind F4, pad ID FE (:201-225). Não reutilizar. A colisão é comprovada para port direto, não a causa do boot antigo.
## Contratos propostos UI/LM (não aprovados)
Usar ABI novo, capability version explícita, comando BRAM versionado após inventário de IDs; nenhum endereço FF07xx legado. MCU lê library.idx via FatFs, valida header/version/offset/count com aritmética checada, páginas limitadas e cópia de resultados no formato do browser existente DB/DC-DF ou buffer a aprovar. Não usar Link. Publicar contagem em BRAM somente após payload completo, status explícito, generation para invalidar após reload, caminho absoluto real da release; preservar file_lfn e fluxo normal de seleção. main.c:83-115 scan_dir, menucmd.c:131-138 cover_from, :507-520 load_rom com patch/MSU e reset; reutilizar mecanismos ao invés de loader paralelo. snes/memmap.i65:152-155 MCU_CMD $2A00 SNES_CMD $2A02 MCU_PARAM $2A04; snes.c:767+ polling. Não manter handle global aberto sobre operação concorrente; load_rom:1749+ descarta dirindex e módulo. Não alocar PSRAM permanente sem inventário dos demais usuários. Fallback browser em índice ausente, inválido ou incompatível.
## Experimentos mínimos propostos (não executados)
1. Baseline upstream completo com artefatos correspondentes por placa; registrar SHA256 e tamanho, reset frio/quente, browser/cover/GameInfo/igmenu. Work recupera evidências anteriores antes de repetir.
2. Comparar binário/link map histórico e upstream: tamanho, header/reset vector, offsets por banco, romprops.offset/load_address, intervalos efetivamente escritos antes de reset. Em build diagnóstico, readback CRC por banco imediatamente após stream e após tema/config/dir writes. Se divergência antes de tema, investigar transferência; se depois, identificar escritor; se CRC correto, investigar reset/vector/handshake.
3. Work audita MK2 LPC, MK3 LPC e MK3 STM32 SD offload, alinhamento/tail e FPGA ready, sem mudança de RTL; se necessário teste sentinel de bancos C0-C3 em build isolado com reset mantido, nunca sobre save. Verificar que 192 KiB baseline é estável antes de testar expansão adicional.
4. Testes host de parser/intervalos e comandos (índice malformado, truncado, paginação, retorno browser, covers e MSU/patch), depois hardware pelo proprietário.
## Limitações
Leitura estática dos arquivos citados via GitHub; nenhum build, síntese, emulação ou hardware. Faltam SHAs de commits das tags, histórico exato da correção, inspeção de fontes de DMA por placa e histórico completo Stage 8. Não alterei código, INBOX nem branches históricas. Nenhum merge. A coordenação deve manter FW-R01 aberto até fechar essas lacunas; baseline é dependência WORK-R03.
