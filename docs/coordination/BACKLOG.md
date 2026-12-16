# Backlog ciclo 14
DONE: preservação, upstream, baseline MK3 build, host C/TS/Node/ARM, WORK-R08, G1 físico básico STM32. P0 preparar diagnóstico FW/UI/UQ-R12, posterior autorização build/ensaio isolado. P0 G2 fence/USB/reset/mapper/placement/canonical restore. P1 Manager classifier/layout, benchmark, port MVP após G2. P2 EXT1 paridade/exclusão explícita antes distribuição; demais placas/features QA. H1 opcional.

C15: R12 revisadas; P0 FW/UI-R13 patches aplicáveis e UQ-R13 auditoria B0. Work aguarda autorização B1, proprietário aguarda B2. D1 terminal offline, sem concorrência; G2 pendente.


C16: R13 patches published; P0 WORK-R09 validation/conditional compile and UQ-R14 actual patch audit. B1 artifact review then B2 explicit physical authorization; no production port.


C17: WORK-R09 host PASS/B1 BLOCKED; P0 FW/UI-R14 corrigir SI2/ownership/early dispatch/containment/terminal. Próximo Work somente após revisão; build menu/STM32, ELF/maps, manifest e B2 pendentes.


C18: P0 WORK-R10 actual compile/link/map and UQ-R15 R14 audit. Release STOP pending boot/ownership/containment/terminal proof. No new generic design cycle.


C19: P0 WORK-R11 D2 dedicated boot and valid menu/real digest STM32 build, placement and containment. B1 review/B2 separate; no production port.


C20: D2 paired build and placement solved. P0 WORK-R12 candidate review package/targeted risk closure, UQ-R16 independent actual D2 audit, then B2 controlled physical test if approved. G2 remains open.


C21: D20 package independently verified but STOP due CRC selftest and BGX. P0 WORK-R13 fix/rebuild/review package; then controlled B2 decision. Preserve D20 evidence. G2 open.


C22: D21 candidate built, B2 GO restricted; await owner Golden/TEN and rollback evidence. No READY agents. G2 open.


C23: P0 rollback confirmation and boot differential FW/UI-R15; B2 D21 suspended, Work blocked. No core changes; G2 open.


Adendo 2026-12-11 13:14 BRT: proprietário renomeou pasta sd2snes experimental e extraiu pasta oficial limpa na raiz. Confirmou retorno do funcionamento; foto mostra browser oficial, lista ROMs, capa DKC2 e fundo. Rollback boot/browser/cover PASS reportado. SysInfo versão ativa e ROM/retorno pós-rollback ainda não reportados. Não afirmar flash MCU verificada independentemente. D21 permanece STOP; Golden/TEN NOT RUN, G2 aberto. FW/UI-R15 devem incorporar este controle A/B/A; nenhuma alteração ao escopo das missões.

C24: P0 WORK-R14 feature mask correction build/package, then B2 review; UI P0 fallback if needed. Rollback functional PASS, D21 STOP, G2 open.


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

2026-12-12 — PATCH-STACK-01: proprietário declarou mandatory ordered multi-patch application, IPS/BPS, original ROM preservation and avoidance of permanent duplicate binaries; promote to required project scope, schedule after current I1/I2/I3 critical path, no implementation authorization now. Profiles, per-profile saves, favorites/recents, manager editing and conflict detection are proposals pending owner UX/technical review. See PATCH-STACKING.md. Existing INBOX unchanged.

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
