# POC-05 M04 — Evidenza Qt/GLFW Linux
31 dicembre 2026. Output trasmesso dall'utente, non rieseguito da ChatGPT.
Checkout 9299a104e43df43669684adc25733149aefb3116, branch chugui/poc-05-cooperative-loop. GCC Debian 14.2.0-19, Qt6Widgets 6.8.2, GLFW 3.4.0 (pacchetto Debian libglfw3-dev 3.4-3). Runner Xvfb, QT_QPA_PLATFORM=xcb.
SHA256 riportati:
- m04_qt_glfw_test.cpp: 386714719bcc90e86ea4788ab4bfa916e09f1b5f27c09b4c763aee67d31081a9
- run-m04-linux.sh: 202d94dc3b5afae7d6678b96331555b6a94a84f415c0fe9f231244ae9a74e738
Directory locale temporanea /tmp/chugui-m04.BV1STZyB, non acquisita integralmente.

## Output dei controlli
```text
PASS GLFW initialized
PASS GLFW window created
PASS Qt widget visible
PASS Qt click and GLFW resize without render frame
PASS Qt continues after GLFW destruction
PASS GLFW reopened
PASS GLFW resize after Qt close
M04 TOOLKIT PARTIAL PASS 7 checks
M04 TOOLKIT PROBE: 7/7 PASS; ChuGL integration PENDING
RUNNER_EXIT=0
```
Avvisi QFont e diagnostica Qt6CTPlatformTheme non bloccanti.

## Interpretazione
PASS parziale del probe toolkit Qt/GLFW: sette controlli distinti. Click Qt programmato e resize GLFW richiesto programmaticamente; nessun input fisico, nessuna prova di chiusura nativa, GPU, ImGui, VM ChucK, sincronizzazione callback, audio o GLFW effettivamente vendorizzato da ChuGL. Non certifica la sicurezza del polling anticipato nel motore. M04 integrazione PENDING; M05, M06 e M07 da completare; POC-05 completo PENDING, POC-06 bloccato. Windows/miniAudicle non certificati. Nessun nuovo POC completo; R1/TGP invariati.
Prossimo gate: definire e testare ownership temporale delle callback GLFW/ImGui nel percorso condiviso, mantenendo il comportamento standalone. Nessun fallback automatico. Nessun merge o modifica ai sorgenti originali con questo commit.
