# UI-R15 — Boot probe P0, candidato opt-in sobre D21
Não aplicar nem compilar sem COORD. Patch isolado do gerador D21: não altera core, tabelas ou startup normal. A variante terminal P0 substitui exclusivamente a primeira rotina GAME_MAIN do menu diagnóstico; não chama subrotinas, não acessa PARAM, não emite nenhum comando MCU. Exige novo ID/manifest/CRC pareado e autorização MCU para liberar reset e manter mapper7 indefinidamente; não usar MCU antigo com menu novo.
```diff
--- a/snes/utils/d1_variants.py
+++ b/snes/utils/d1_variants.py
@@ -34,6 +34,34 @@
 """
+import os
+if os.environ.get("BRAM8_BOOT_PROBE") == "P0":
+    boot = """GAME_MAIN:
+  sei
+  cld
+  rep #$30 : .al : .xl
+  lda #$0000
+  tcd
+  sep #$20 : .as
+  lda #$00
+  pha
+  plb
+  stz $4200
+  stz $420b
+  stz $420c
+  lda #$8f
+  sta $2100
+  stz $212c
+  stz $212d
+  stz $212e
+  stz $212f
+  stz $2130
+  stz $2131
+  stz $2133
+  stz $2121
+  lda #$1f
+  sta $2122
+  stz $2122
+  lda #$0f
+  sta $2100
+d2_probe_stop:
+  bra d2_probe_stop
+
+"""
 main = main[:start] + boot + main[end:]
 assert main.count("  jsr cover_init") == 1
 main = main.replace("  jsr cover_init", "  ; D2 has no cover producer.")
```
O hunk acima é candidato de revisão; linha inicial aproximada, contexto real D21 após cadeia WORK-R11/12/13. Para evitar erro de contagem/linha em aplicação, patch efetivo separado boot-p0.patch. P0 gera vermelho puro CGRAM0 BGR555 $001F, sem layer/colormath/HDMA/NMI; PPU force blank durante writes, INIDISP $0F depois. Sem waitblank, sem dependência WRAM DMA/renderer, sem alteração persistente. Não faz afirmação de causa se continuar preto. Se vermelho, prova execução do checkpoint e vídeo básico nesse novo par, não prova que D21 original chegou nele.
