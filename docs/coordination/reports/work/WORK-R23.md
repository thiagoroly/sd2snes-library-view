# WORK-R23 · Consolidação I2 · ciclo 44

**DONE para execução e entrega de revisão. G2 aberto.** Nenhum teste físico, operação em cartão, nova FPGA, PICK, merge ou ativação de produção. O PASS do proprietário continua restrito ao I1 de R21. A coordenação decide a revisão e qualquer autorização futura.

## Entrega

[WORK-R23-I2-REVIEW-ONLY.zip](https://chatgpt.com/library?file_id=libfile_45179e2d2fc88191974aef1c068de1fb&account_id=personal) no espaço privado do proprietário, caminho Retro game/WORK-R23-I2-REVIEW-ONLY.zip. **739.083 bytes**, SHA-256 `26db93d0977d099be4e7a67c70d39b5cdd31b9811a2b8747f79b352232e2c603`. Somente revisão. A base completa continua sendo o ZIP oficial v3.0.1. O complemento contém 26 arquivos em overlay/ e quatro documentos. Ver [roteiro, limites e restauração](../../evidence/WORK-R23/REVIEW-ONLY.md), [manifesto](../../evidence/WORK-R23/MANIFEST.tsv), [referência oficial](../../evidence/WORK-R23/OFFICIAL.tsv) e [comparação e releitura](../../evidence/WORK-R23/archive.log).

| Componente | Bytes | SHA-256 |
|---|---:|---|
| menu.bin e m3nu.bin, cada | 458752 | 06f7b0817a26377cbaa4fd9bd8de59d29f503d1d234342db20158893ec369e91 |
| firmware.stm | 165456 | e5d0b0286c40a3dbd0b55c6f1c2dc72356d2427d93d737da43fd2921b1124eb8 |
| igmenu.bin oficial | 58005 | 950e49b3e74453e073ba2c9de256c04b40e3ed3a46078cad8700075116ad050a |
| fpga_base.bi3 oficial | 169008 | 25442ae6484abcb68415d5013132f97205ba26581c5790eabcd20f34d3e60f96 |

O par 3.0.1-I2B8-01 tem CRC32 de menu 81986EE3 e ID ARM A549D9CE. Cada overlay 1, 2, 5, 6 e 7 foi validado por magic, tamanho, ID e CRC do corpo com campo de CRC zerado. O índice LM-R12 tem 564 bytes. Os seis .sfc são textos de teste, nunca executáveis. Confirmei novamente o hash do ZIP R21 preservado, 2d4a135ad6d370baf3caefd9a0cf59f2a874b8b270de2341e08bbdb77dcec365.

## Evidência e escopo

A árvore R22 b9995dc5add9cdeb2470206b4c2f24fa8972fa20 foi reproduzida desde R20 d631bb225f131b1bb95a8197a1b6d8b72a6ef5fc. Aplique em ordem **todos** os deltas 01 a 06 em [WORK-R23](../../evidence/WORK-R23/). Replay independente por git apply --index, diff --check e write-tree deu 41170ab49a77c96f7776e4d7b1a77273a885b221. Os checkpoints cumulativos na coordenação são 5ad63d1, bb7bf60, 3655cc0 e e895746. A implementação local está em work/i2-r23. O primeiro checkpoint isolado ainda precisa da correção 03. Em cópia exclusiva para revisão, review-only.patch sobre os seis deltas produz 5d981c1ccc63493b10b4550d60f34b47fe7d5be6. Nunca combinar com sizing-only.patch ou a aprovação de R21.

**Retorno.** O R22 liberava o reset e reabilitava efeitos do SysTick antes de concluir a saída do serviço. O R23 mantém reset e i1_offline desde o COMMIT aceito até a volta de library_i1_enter por sysloop.c 44 e 97 a main.c 568, cmd=0 e nova iteração em 528. SysTick em stm32f4xx/timer.c 31–34 só avança ticks durante o selo. O reset é liberado em i2_restore.inc após verificar CMD e resposta zerados. Oito amostras separadas por 2 µs e nova leitura dos dois bytes precedem a publicação de 55 pelo MCU em 2A02. Nenhuma limpeza de 2A00 após a liberação nesse caminho. A mão oposta é o comando escrito pelo SNES em 2A00. O pedido READDIR posterior demonstra progresso da CPU no teste. O RDY isolado não comprova recepção.

O trecho de retorno chama o stream estrito de memory.c 415–480, exige tamanho, seek, total, posição, close e reset. Lê de volta 0x70000 antes e depois dos escritores e mais 6608 bytes nas quatro faixas. Verifica configuração, status, clipboard, sentinela FFFF00 de sram_reliable, aviso de overlay, PAD, comando, campos aquecidos 2AFD/2AF9 e parâmetros. Verifica reset nos limites das chamadas e leituras, sem pretensão de detectar pulsos entre amostras. O retorno força raiz, desliga autoboot, intro e handoff e evita cfg_save e o loop externo de carga. O cfg_save pré-existente do boot normal em main.c 466 não foi removido. O dispositivo de teste aborta em disk_write.

**Restrição deliberada.** A pergunta do tour apareceu em emulação com versão zero. A admissão e a restauração exigem tour >=5 e ausência de pergunta de relógio. As rotinas externas de theme.c 283–384 e 485–515 podem retornar após falha parcial sem propagar resultado. Por segurança I2 exige tema e fonte internos, sem remoção de borda ou antialiasing. Não altera preferências. Uma recusa após selecionar o item experimental é terminal. A prova de retorno vale para esse perfil controlado.

**Overlays e pilha.** sysinfo_pass volta pelo veneer antes do selo. ovl_enter incrementa a profundidade, stub.h a decrementa na volta. O retorno exige profundidade zero e módulo inativo. ovl_recheck invalida o cache, ovl_check confere os cinco cabeçalhos e ovl_ensure recarrega e confere o corpo 1. ovl_read recusa módulo vivo ou profundidade não nula antes de module_gate. mod.stop em module.c 177 é inalcançável sem mod_live. Nenhum produtor de módulo roda no trecho selado. Os slots Thumb 0, 2 e 3 apontam para OVL_theme_apply, OVL_theme_font_edges e OVL_theme_font_file. As três chamadas usam o mesmo overlay residente, sem troca sobre frame vivo.

[ELF e guardas](../../evidence/WORK-R23/review-guards.log) e [pilha](../../evidence/WORK-R23/review-stack.log) incluem veneers para flash e código interno do overlay. Cadeia máxima modelada 1544 B, incluindo main e sessão, tema até 1192 B com chamadores. Somando SysTick 88, TIM2 0 e duas exceções hard-float de 108 B chega a 1848 B. Distância BSS–topo 32442 B. Modelo de R20, sem faults, outros contextos nativos ou medição física. [Build final](../../evidence/WORK-R23/review-build.log) usa flash 164790 B e RAM 32982 B. Menor folga de overlay 92 B antes de FIL. C0 livre 124 B, C5 livre 33411 B. 489 símbolos WRAM nativos preservados, tempos em 7E0F5F–7E0FAE, flag em 7E0FAF. O [opt-out](../../evidence/WORK-R23/build.log) reproduziu os três menus R20 byte a byte. Só bytes 5–8 do STM diferiram. genhdr.c 193–207 e 231–234 gera o identificador de versão pelo relógio sem -v. O CRC de conteúdo está em 12–15 com origem zero.

## Testes finais

[53 registros PASS e auditoria de mapas](../../evidence/WORK-R23/review-joint.log). Casos de 0, 1, 4, 10 e 11 títulos consumiram respectivamente 58, 76, 128, 233 e 466 transações do cliente no cenário principal. Cobertura de next/prev, geração nova, SysInfo nativo antes/depois de restage e após retorno, intenção expirada/repetida, B durante BUSY, fechamento com erro, token, nonce, ticket, fragmento, epoch, sequência, timeout, COMMIT ausente/duplicado, drain tardio, reset, RDY antigo, CMD tardio preservado, CRC dentro e fora das faixas, CFG/status/clipboard/sentinela/aviso corrompidos e ID/CRC inválidos de overlay. Cover pendente bloqueou antes de restage. Entrada travada emitiu zero comandos.

[Traço contínuo](../../evidence/WORK-R23/review-continuous.log). O executor 65816 de R19 conduziu a primeira sessão ao COMMIT. O Snes9x recebeu a mesma memória restaurada pelo C e percorreu reset, coldboot, READDIR 0A, menu com I1/ visível, X, três movimentos para baixo e A. O FM 50, SI 03, saída 55 e transporte 5B conduziram à lista Alfa, Aurora, Beta e Cafe. Y abriu os tempos, B fechou e o PC ficou em C0FE82. O monitor não viu acesso da CPU à janela 2A00–2FFF entre COMMIT e reset. Novo reset e READDIR produziram a lista de raiz novamente. [Segunda execução](../../evidence/WORK-R23/review-toggle.log) mostrou que Y outra vez restitui exatamente o hash RGB da lista. [Controle opt-out](../../evidence/WORK-R23/stock.log) com imagem nativa substituída no modelo manteve Memory test na quarta posição. Não executei o teste destrutivo de memória nem validei renderização de capa real.

O ensaio compila em host o código C do SysInfo, inclusive a capacidade e f_getfree, FatFs sobre FAT12, menu_cmd_readdir e scan_dir, restauração, transporte e publicadores. Os arquivos de overlay são os do ARM final. Os destinos em Thumb foram conferidos estaticamente e seus corpos relevantes foram compilados em C no host. A ponte modela PSRAM, mapa, controle, registradores, dispositivos e reset. O serviço cooperativo despacha comandos específicos em vez de executar o main ARM inteiro. O teste não simula eletricamente DMA, CIC, SGB, clocks, USB ou a temporização concorrente das interrupções. Inglês, pasta simples, sem ordenação, CJK, capa ativa ou MSU. Não permite concluir tempos físicos nem compatibilidade universal.

Y mostra valores hexadecimais, HZ=100 nominal em stm32f4xx/timer.h e SYSTICK_DESIRED_MS=10. RESTAGE começa no FM da seleção, não no contato do botão. SYSINFO, PREPARE e ACQUIRE registram trabalho e passagens ou bytes. BACKEND mede a abertura, FFFFFFFF indica contagem indisponível. WIREPUMP e EXCHANGE incluem trabalho interno e não são parcelas aditivas. O primeiro 1F/8 congela OPEN logo após desblanking, com o primeiro END na coluna auxiliar. RENDER é a diferença e inclui sincronização, comunicação e uma espera por borda VBlank. SESSION continua incluindo permanência. Não há decomposição física de FAT, agrupamento, transporte e PPU. Os ticks do host são sintéticos e os zeros não significam duração física nula.

## Reprodução

Use worktrees novas sobre R20, aplique WORK-R22/0*.patch e em seguida WORK-R23/0*.patch em ordem. D aponta para o caminho absoluto de evidence/WORK-R23, E para o pai. Gere out23 sem flags e lock23 com LIBRARY_I1=1 LIBRARY_I2=1. Em review23 aplique também review-only.patch. Ferramentas snescom/sneslink 1.8.1.1, GNU awk 5.3.2, Arm GNU 13.3.Rel1, GCC host, Python 3.12. Exemplo em review23 com ZIP oficial em OFFICIAL e checkout libretro/snes9x af870e0e46e02c64818d02db221040cc06d4aafc em S9.

~~~bash
set -eu
A=src/obj-mk3-stm32
T=$(mktemp -d)
make -C utils
make -C src/utils
mkdir -p "$A"
python3 "$E/WORK-R03/extract-cfgware.py" "$OFFICIAL" "$T/mini.zx0"
utils/bin2c "$T/mini.zx0" cfgware >"$A/cfgware.h"
make -C snes LIBRARY_I1=1 LIBRARY_I2=1 I1_SANDBOX_ENTRY=1 -j1 menu.bin m3nu.bin igmenu.bin map
make -C src LIBRARY_I1=1 LIBRARY_I2=1 CONFIG=config-mk3-stm32 -o obj-mk3-stm32/cfgware.h -j6
export ARM23="$A" REVIEW23=1
python3 "$D/verify.py" .
python3 "$D/guard.py"
python3 "$D/review-stack.py" "$A/sd2snes.elf"
bash "$D/check.sh" ../lock23/snes ../out23/snes
bash "$D/bridge.sh" "$S9"
CONTINUOUS=1 python3 "$D/test.py" ../lock23/snes ../out23/snes "$T/native"
CONTINUOUS=1 TOGGLE=1 python3 "$D/test.py" ../lock23/snes ../out23/snes "$T/toggle"
python3 "$E/LM-R12/fixture.py" "$T/fixture"
mkdir "$T/docs"
cp "$D/REVIEW-ONLY.md" "$T/docs/"
python3 "$D/package.py" . "$OFFICIAL" "$T/fixture" "$T/review.zip" "$T/docs"
~~~

A mini FPGA regenerada por bin2c coincidiu com o cabeçalho utilizado. Os endereços do script de pilha são específicos do ELF. O manifesto de desenvolvimento segue em zero. Só a cópia de revisão usa I2_REVIEW_R23 e rejeita aprovação I1, ausência de I2, alvo incorreto e CRC diferente. [Verificações dos binários](../../evidence/WORK-R23/review-verify.log). Não publicar uma recompilação como se tivesse os hashes desta entrega.

**Recomendação.** Revisar a guarda do perfil interno, trajetória de reset e orçamento do overlay 1 antes de decidir sobre teste de bancada. Se houver autorização separada, começar pelo controle oficial e P0 do roteiro. Não avançar a PICK ou migração enquanto G2 ficar aberto.
