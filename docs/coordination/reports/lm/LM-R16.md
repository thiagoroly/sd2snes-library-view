# LM-R16 — Escala v1 e desempenho de I2
2026-12-14 | DONE proposto para escopo host; FatFs em escala ainda não executado. INBOX ciclo41, REVIEW-C41, I2-CONTRACT, LM-R12/R13/R14, WORK-R17/R21, UQ-R21 (0803a3d4634a7029e3ff660280ccfd812b6edaca), UI-R22 (7e8544c7ff1fa5e4b404452bf7a410694e42d403) consultados. I1 físico funcional restrito e rollback reportados; G2 aberto. Não autorizar manifesto, pacote ou hardware.

## Entregas e execução
Preservados commits parciais 25f6574, 4081ab4, 20426fb e fixture R12 564B SHA256 e3000b1c9507f492d77f532f2879f738be88474c0ab8f165b87d38175c355a73. Git terminal falhou DNS; recuperação manual via conector, hashes git hash-object EXATOS para reader.c, pipeline.c, adapter.c, scale-fixture.py, benchmark.c, conforme scale-execution.log. GCC 14.2.0 e Python3.13.5 reais. Gerados 4 conjuntos com placeholders textuais NÃO ROMs, grupos monotônicos, group0 singleton, regiões/revisões/kinds, títulos iguais, prefixos longos, CP1252, Unicode indisponível, arquivos ausentes e metadados opcionais. 
| Releases | idx bytes | Elegíveis | Títulos |
|---:|---:|---:|---:|
|100|8669|94|30|
|1000|84446|934|305|
|8000|673839|7470|2422|
|16000|1347252|14940|4844|
Hashes SHA256 de índice e sequência integral dos representantes publicados em [scale-execution.log](../../evidence/LM-R16/scale-execution.log). Oráculo Python independente usa objetos fonte, não saída do C. Distribuição 16 B x 16 S x 8 L x 8 arquivos, 4 componentes. Contagem teórica máxima por consulta 17+16+8+8+4=53 (inclui sd2snes e EOD, sem arquivos auxiliares host/dot adicionais); abaixo cap64 R17 para árvore controlada. Não representa diretórios de usuário arbitrários, LFN slots, setores ou FAT fragmentada. Arquivos de oráculo não destinados ao cartão.

## Resultados reais
Reader congelado executado 3 OPEN por escala, todas DONE e grouped. 4 referências independentes C (ordinais completos SHA, primeira/segunda/última, cinco queries, total e elegíveis) coincidiram; POSIX STAT real, materialização em RAM só na referência, não firmware. ASan/UBSan da referência em quatro escalas exit0. Adapter congelado executado nas quatro escalas x 2 modos (STAT POSIX real e sintético) x 6 páginas (first, second, reverse, TWIN, missing, warm) =48 páginas, e outras 48 em ASan/UBSan. Todas 96 status DONE, ordem de páginas, total e ordinais exatos. LSan off. Sem wire/65816 nesta rodada. [reader-scale.c](../../evidence/LM-R16/reader-scale.c) 487eac3, [scale-execution.log](../../evidence/LM-R16/scale-execution.log) 5bd65af, [cpu-ticks.log](../../evidence/LM-R16/cpu-ticks.log) 19da246. 
| Releases | OPEN bytes | Primeira página bytes | STAT/página | Primeira ms POSIX | Warm ms POSIX |
|---:|---:|---:|---:|---:|---:|
|100|208511|987377|99|2.114|0.722|
|1000|2584100|10520550|992|20.631|16.542|
|8000|18684510|111463100|7937|175.345|129.608|
|16000|37411896|230498168|15874|342.344|231.596|
Tempos únicos do adapter em host, sem cold OS garantido; três OPEN isolados têm raw min/med/max no log. Primeira inclui OPEN, warm não; ambos fazem scan/STAT integral. OPEN de 16k 73074 cache misses, 1491252 steps; primeira 450206 misses, 1634092 scan steps, 1409 projection, 31587 ticks cpu256/io16, CPU341738us/STAT59165us. Warm 377132 misses/193086272 bytes/15874 STAT; segunda 405217 misses/207465460 bytes. Busca sem resultado ainda 49752 misses/25471032 bytes/15874 STAT. Bytes são solicitações do callback, NÃO setores nem tráfego SD físico. POSIX metadata cache, stdio buffering e scheduler afetam tempos; synthetic STAT não representa FAT. Não comparar diretamente 342ms host com 17.5s físico. Nenhuma meta I2 comprovada no hardware.
 
## Diagnóstico e candidato escalável
Grouping monotônico já é O(N) no reader/pipeline; topK bounded O(G*K*L) comparação de bytes (K<=11), sem quadratic grouping. Principal amplificação é cache único de 512B alternando setores records/strings/region e dois títulos no comparator. 16k idx1.347MB -> 37.4MB OPEN (27.8x), primeira230.5MB (171.1x), warm193.1MB. Cada página faz N STAT; R17 callback enumera pais até EOD e cap64, sem prova de latência interna. Em 16k, 15874 x 53 =841322 f_readdir como limite teórico da fixture, não medição. 
Experimento adicional real: cache LRU abaixo do callback existente, não altera reader, etapas, disponibilidade ou resultado. 4 escalas x 4 capacidades x 6 páginas =96 páginas PASS com STAT POSIX. [cache-benchmark.c](../../evidence/LM-R16/cache-benchmark.c) c30dd89, [cache-execution.log](../../evidence/LM-R16/cache-execution.log) 4f1ce7a.
| Slots adicionais de 512B | Primeira backend bytes 16k | Warm backend bytes 16k |
|---:|---:|---:|
|0|230498168|193086272|
|2|73808648|38770384|
|4|32962796|20440936|
|8|17670864|13987176|
|16|4015644|1559220|
4 slots reduzem primeira 85.7%, 16 slots 98.3%. Memória de dados adicional teórica 1024/2048/4096/8192B + tags; wrapper host sempre aloca 16 slots, não afirmar ARM cabimento. Sem sanitização do experimento adicional. Recomendo testar primeiro caches dedicados records/strings e comparação com 2-4 slots, mesma prova estrutural, invalidação na geração/stop/erro, sem reutilizar cache após troca de snapshot. Não alterar formato v1 ou habilitar FAST. Testar cache de enumeração por diretório somente com ownership/snapshot imutável e limite explícito; nunca aceitar alias/ignorar duplicata/IO. Para agrupamento não monotônico, manter recusa atual até aprovação de permutação verificada ou workspace MCU/PSRAM com lifetime comprovado; não reescrever índice silenciosamente. Precomputação de representantes em sessão pode eliminar repetição de STAT apenas com prova de disponibilidade e geração imutável, orçamento e aprovação; não implementada. 
FAT12 real R17 já validou baseline pequeno; cap64 e 4 componentes são restrições reais. Escala FatFs não executada nesta rodada (checkout DNS indisponível, ff.c upstream não local, ferramentas mformat/mkfs.fat ausentes). Não alegar equivalência POSIX. Work futuro deve integrar escala com real FatFs R0.11/R17 bridge, instrumentar disk_read/sector/seek/readdir, separar cold mount/warm session e FAT32 cluster32KiB, sem cartão real. Não repetir baseline congelado sem necessidade. 

## Integração C41
UQ-R21 identificou SysInfo magic zero como causa concreta da regressão nativa e custos de restage262144B, 2x5229B ranges na seleção, boot458752B separado. Não atribuir 17.5s a uma fase sem marcação. UI-R22 modelo de navegação host exige opaco prev/next e identidade compartilhada, B ocupado pendente; benchmark confirma primeira/segunda/reversa e queries do adapter real, mas não testa UI/wire/RETURN nem cancelamento ocupado. Não conflitar com negociação I2. Instrumentar owner/SD/FAT/reader/wire/PPU independentemente; sem comandos pós FENCE. 
## Reprodução
Original driver run-benchmark.py preservado; seu -Werror falha por função estática reply_i1 não usada; compile benchmark com -Wno-unused-function apenas, ou novo [verify-scale.py](../../evidence/LM-R16/verify-scale.py) 758eec4 que automatiza mesmas verificações e salva raw logs. Executar python3 verify-scale.py /tmp/lm16-new em checkout; exige diretório novo. Script consolidado publicado após execução manual equivalente, ainda não executado como script completo nesta rodada. Os 96+96 testes são reais, não contar script como rodada extra. Os sorts futuros ano/players/genre/dev/chip são apenas golden Python, não suportados/testados pelo adapter. Não executar com python -O (asserts). Sem mudança de produção/Manager/firmware, INBOX, fixture congelada, FPGA, hardware, cartão, manifesto ou merge. G2 aberto; Work aguarda COORD.
