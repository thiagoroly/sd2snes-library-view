# Estado — G1 PASS básico / ciclo 14
Alvo v3.0.1 3f61965fcf2ba3dd934c91750264dbacec7ab8fd. Históricos FW333d3ea04d1910ee622c1f0f5f774f1ab10535b6, Manager e58721095f7b47174c6fe22f1830193bec2c19ea. G1 físico oficial/rebuild PASS básico reportado 2026-12-10 no FXPAK PRO STM32, 60Hz CPU/PPU 2/1/3. WORK-R08 host codec60/165 frames PASS, LM-R11 93+41 PASS. G2 aberto, preparar diagnóstico BRAM8/5B candidato sem build até revisão; placement/fence/USB/reset/mapper/FAT pendentes. EXT1 fora caminho crítico. Sem port integrado.

C15 (2026-12-10): contrato D1 consolidado, R12 especificações revisadas, FW/UI/UQ-R13 READY para patches reais e auditoria. Work/LM aguardam. Sem build/diagnóstico físico novo. G1 permanece PASS básico STM32; G2 aberto.


C16: FW/UI-R13 patches present NOT RUN; UQ-R13 contract audit only. WORK-R09 and UQ-R14 READY, isolated compile conditional; no physical approval. G1 basic STM32 PASS, G2 open.


C17: R13 patches apply PASS, core377 frames e777 negatives PASS, UQ static tables358/358. B1 BLOCKED antes compilação, nenhum ZIP. FW/UI-R14 READY, ID D17B8-02, Work/UQ/LM aguardam. G1 básico STM32 PASS/G2 aberto.


C18: FW-R14 and UI-R14 incremental patches received (UI report pending), no target build yet. WORK-R10/UQ-R15 READY; sandbox compile allowed, physical release blocked. G1 STM32 PASS/G2 open.


C19: D17 assembly PASS/link FAIL C6+3010, STM32 compile-only sentinel PASS, WRAM111B/core132B. WORK-R11 READY D2 dedicated boot, UQ/FW/UI/LM waiting. G1 STM32 basic PASS/G2 open, no physical package.


C20: D19B8-03 paired build PASS real CRC8F4BC21D; C5 free26936 C6 free9477, core132B/WRAM111B, linked358 frames match. No archive or hardware execution. WORK-R12/UQ-R16 READY. G1 STM32 basic PASS, G2 open.


C21: WORK-R12 D20 package published, UQ-R16 independent archive audit DONE STOP physical two P0. WORK-R13 READY D21B8-05 corrections; all other agents wait. G1 basic STM32 PASS, G2 open. No physical authorization.


C22: D21B8-05 exact archive SHAaf34c15c3e396f6d75c099131fe843a260962911380eefd027cb7a58cc6f3b15 authorized controlled B2, not yet run. G1 basic STM32 PASS, G2 open. WORK-R13 AWAITING_HARDWARE; D20 STOP.


C23: D21 boot FAIL physical reported 2026-12-11, hashes correct per owner, signal black, no UI/Golden/TEN. Rollback pending. FW/UI-R15 READY, Work blocked; G1 historical basic PASS/G2 open.


Adendo 2026-12-11 13:14 BRT: proprietário renomeou pasta sd2snes experimental e extraiu pasta oficial limpa na raiz. Confirmou retorno do funcionamento; foto mostra browser oficial, lista ROMs, capa DKC2 e fundo. Rollback boot/browser/cover PASS reportado. SysInfo versão ativa e ROM/retorno pós-rollback ainda não reportados. Não afirmar flash MCU verificada independentemente. D21 permanece STOP; Golden/TEN NOT RUN, G2 aberto. FW/UI-R15 devem incorporar este controle A/B/A; nenhuma alteração ao escopo das missões.

C24: rollback boot/browser/cover/MMX/hotkey PASS reported, SysInfo version not separately confirmed. D21 defect brightness limit0 confirmed source/RTL, FW patch received report absent, UI probe fallback. WORK-R14 READY D24, no hardware authorization.


C25: WORK-R14 D24B8-06 build pareado PASS, feature spy ED07A0, B2 GO restrito STM32 controle G1; aguardar proprietário. D21 STOP, P0 fallback não ativado, G2 aberto.

C26 (2026-12-12): D24 boot, Golden and TEN physical PASS on reported G1 STM32. Golden 003C observed frames/0091 replies/0092 sent/0312 bytes; TEN 0047/00D3/00D4/05DA. CRCs exact, FENCE SENT local. Rollback pending; G2 remains open. FW/UI/UQ/LM/Work wait for rollback and COORD next mission; no concurrent/reset tests authorized.

C27 (2026-12-12): proprietário confirmou restauração oficial e funcionamento normal. Rollback funcional PASS reportado, sem logs de SysInfo/hash/flash independentes ou enumeração de testes individuais nesta confirmação. B2 D24 encerrado no escopo sintético offline STM32. G2 aberto; iniciar preparação de integração incremental, preservar D24 e R03.

C28: LM-R12 host82 + filesystem5/5 PASS, FW-R16/UI-R16 partial, UQ-R17 criteria only. Consolidate actual interfaces, FW-R17/UI-R17/LM-R13 targeted executable patches; Work awaits. G2 open, no target build or hardware.

C29: FW-R17 native wrapper and LM-R13 public TU/runner received untested; UI-R17 C reference and revised validator received, report absent, native client incomplete. Authorize WORK-R15 host integration/ARM compile-only and targeted UI-R18 assembly completion; no physical package/target release. G2 open.

C30: WORK-R15 host integration PASS (LM runner1471 checks/631 exchanges, latest937 exchanges), ARM linked with admission disabled; UI-R18 assembly source received, report absent, native integration incomplete. WORK-R16 sandbox assembly/link and targeted corrections, UQ-R18 actual owner/renderer audit. G2 open, no hardware.

C31: WORK-R16 linked SNES/ARM PASS with admission disabled, linked validator/CRC/renderer subset PASS, real FAT12 clean/dirty read-only PASS, SFN alias counterexample. UQ-R18 report absent. FW-R18 targeted native ownership/ingress, UI-R19 resident gate/classic renderer, LM-R14 canonical FAT identity. Work awaits consolidated fixes. G2 open, no hardware.

C32: FW-R18 offline/owner patch and LM-R14 canonical FAT patch received unexecuted, UQ-R18 audit reviewed, UI-R19 resident/classic snippets partial (report absent). WORK-R17 consolidated sandbox integration, real FAT regression, resident proof and classic closure; manifest remains0 until review. No physical release. G2 open.

C33: WORK-R17 consolidated builds PASS with manifest0, FAT12 canonical regression PASS, row CRC4DBB7A54 four rows/612B, native caller still absent. FW-R19/UI-R20 targeted resident admission and renderer closure; permit subsequent explicitly non-distributable sandbox enabled-manifest build only after concrete range review. No physical approval; G2 open.

C34: FW-R19/UI-R20 actual patches received, reports absent at repeated lookup. WORK-R18 authorized consolidated native link and separately sandbox-only active path compile conditional on real range coverage and negative gate tests; default manifest0, no physical package or admission authorization. G2 open.

C35: WORK-R18 native candidate linked but unconditional resident STOP and manifest0 remain; owner/sysloop host PASS. Pivot I1 to minimal deterministic local display using established D24 graphics or simpler direct PPU, no native window/BGX/theme dependencies after selection; retain native browser before entry. UI-R21/FW-R20 targeted executable delta, UQ-R19 independent range/owner audit. Work awaits consolidated patches. No physical release/G2 closure.

C36: UI-R21 local renderer and UQ-R19 reviewed; FW-R20 owner files partial, missing call-site integration/report; WORK-R19 authorized isolated integration, exact restage/audio/writer seal, linked local renderer tests and non-distributable active sizing conditional on closure. LM-R15 host validator 12 tests + CLI PASS, research accepted only, profiles/schema/saves unapproved, no I1 change. G2 open; no physical package/admission release.

C37: WORK-R19 integrated local renderer linked execution PASS scripted MCU, actual owner/restage/sealed SI2 host PASS, active ARM sizing non-admitting 163027 flash/32738 RAM, no physical package. Freeze local renderer and protocol unless concrete defect. FW-R21 boot resident provenance + writer closure; UQ-R20 independent audit and bounded physical release criteria. Work waits. G2 open. No hardware approval.

C38: FW-R21 boot-provenance.patch/gen-manifest.py received, report and joint adapter absent. UQ-R20 audit reviewed. WORK-R20 authorized targeted integration and joint real-code harness; fix pre-theme placement and semantic menu identity, separate locked default boot from sandbox candidate provenance. No physical package or approval. G2 open.

C39 2026-12-13: WORK-R20 joint actual C/linked 65816 PASS on modeled devices, 111 frames/110 replies, four rows612 CRC4DBB7A54; boot negatives and session negatives PASS. Accept scoped software integration. WORK-R21 authorized exact matched active candidate build and review-only package with final linked guards, boot provenance/stack checks, rollback instructions. No installation authorization until COORD reviews package. Defaults remain locked, G2 open. No new agent research cycle.

C40 2026-12-13: WORK-R21 reviewed, exact archive SHA 2d4a135ad6d370baf3caefd9a0cf59f2a874b8b270de2341e08bbdb77dcec365 authorized for controlled STM32 physical P0 then I1 only, conditional on matching hashes and official baseline. No production release, G2 open pending results and rollback. All agents wait.

C41 2026-12-14 BRT: R21 physical I1 functional PASS on tested STM32, four titles/612B/owner-confirmed displayed CRC4DBB7A54, 113 replies, local FENCE; owner confirms official firmware restored and working. P0 partial due native SysInfo update warning, glyph defects and 17.5s opening remain. G2 not blanket closed; I2 development authorized, physical/production release not. FW-R22/UI-R22/UQ-R21/LM-R16 READY, Work waits. Freeze I1 evidence and no redundant replay. See REVIEW-C41 and I2-CONTRACT.md.

C42: LM-R16 host accepted; 4-slot cache candidate only. UI-R22 host partial accepted; FW-R22 partial semantics PREPARE/ACK/COMMIT direction accepted, encoding not allocated. FW-R23/UI-R23/UQ-R22/LM-R17 READY; Work WAIT. See REVIEW-C42. G2 open.

C42 2026-12-14 BRT: LM-R16 accepted scoped host scale and cache evidence; real FatFs/ARM timing pending. FW-R22 partial (five evidence files, no report/tests); UI-R22 scoped host pass, no 65816 integration. UQ-R21 accepted. Approve controlled MCU reload/reset-to-root and two-phase return semantic design only, no wire IDs reserved or physical authorization. FW-R23/UI-R23/UQ-R22 ready; LM waits, Work waits. See REVIEW-C42.

C43 2026-12-14 BRT: FW-R23 partial checked-close.patch added, no report/tests; UI-R23 explicit implementation-incomplete report, no new tests. UQ-R22 accepted. Stop repeated FW/UI activations; transfer integrated I2 implementation to WORK-R22, other agents WAIT. No physical/manifest/release approval; G2 open. See REVIEW-C43.

C44 2026-12-14 BRT: WORK-R22 development accepted scoped, tree b9995dc5add9cdeb2470206b4c2f24fa8972fa20, 35 reported PASS records, linked I2 pages/return and modeled reload, native slices only. Manifest0, G2 open. WORK-R23 READY for actual restore closure, continuous native boot/browser, local diagnostics and regression; UQ-R23 READY independent audit. FW/UI/LM WAIT. No physical package approval.

C44 2026-12-14 BRT: WORK-R22 accepted scoped development integration (tree b9995dc5add9cdeb2470206b4c2f24fa8972fa20), 35 logged joint PASS records, locked/opt-out builds, no continuous native browser proof. WORK-R23 READY for consolidation and review-only package preparation under separate gate. G2 open, physical installation not authorized. See REVIEW-C44.

C44 2026-12-14 BRT: accept WORK-R22 scoped development, tree b9995dc5add9cdeb2470206b4c2f24fa8972fa20, 35 PASS log records, linked CPU/actual C/FAT12 with modeled devices and separate native slices. No physical authorization. WORK-R23 READY for consolidation, other agents WAIT. See REVIEW-C44.

C45 2026-12-15 BRT: WORK-R23 reviewed and exact R23 I2 candidate authorized for controlled owner-only P0/I2 physical experiment on FXPAK Pro STM32 60Hz, secondary healthy SD, internal assets/profile and offline restrictions. G2 open; all agents WAIT. No production approval, I3/PICK or other build. See REVIEW-C45.

C46 2026-12-16 BRT: owner reports firmware restored after R23 black-screen entry failure >120s. Native SysInfo observed normal, I2 not reached. Restore reported, individual functional checks/hashes not separately confirmed. R21 scoped I1 PASS preserved. WORK-R24 READY for differential diagnosis and functional correction; all other agents WAIT. No physical authorization. See REVIEW-C46.

C47 2026-12-16 BRT: WORK-R24 scoped diagnostic delivery accepted; exact R24 diagnostic candidate authorized for one controlled owner-only filmed P0/I2 attempt, after official baseline and hash checks. Physical cause unknown, G2 open. All agents WAIT. See REVIEW-C47.

C48 2026-12-17: owner restored official and built-in theme/font via UI after M21. One conditional unchanged R24 retest authorized per REVIEW-C48; no code changes, G2 open, all agents WAIT. External theme support remains required for final product.
