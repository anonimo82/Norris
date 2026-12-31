# POC-05 — Evidenza Qt Widgets Linux CLI parziale
31 dicembre 2026, 12:55:28 UTC. Risultato trasmesso dall'utente, non rieseguito da ChatGPT.
Checkout f0fba93208caab99ff9ca3e1f02bfb3816e6efc6; Linux derp-x8664 6.12.101+deb13-amd64 x86_64; GCC Debian 14.2.0-19; Qt6Widgets 6.8.2; Xvfb/xcb tramite runner.
File non tracciati AGENTS.md e build/, nessuna modifica tracciata riportata.
SHA256 riportati dal runner:
- qt_loop_test.cpp: 1aaec4b27039d6f33927ca97fb5486936842ff7bff0a4e22b43d77b65200bcff
- run-qt-linux.sh: bb6cf3afc7f1083b2202b3fd2d4a5975118a9e435d6d2bcc43014fa8bc6fd1f2
Directory locale delle evidenze: /tmp/chugui-poc05-qt.ZdcO2IIE (temporanea, non acquisita integralmente).

## Estratto dell'output fornito
```text
PASS Qt widget visible
PASS Qt queued click while peer frame not ready
PASS peer advances without consuming frame
PASS peer consumes one ready frame
PASS frame consumed once
PASS request Qt close
PASS Qt deferred deletion
PASS peer continues after Qt close
PASS Qt reopened; stale token rejected
PASS reopened Qt receives queued click
PASS shutdown destroys Qt widget
PASS shutdown exactly once
PASS Qt widget visible
PASS Qt queued click while peer frame not ready
PASS peer advances without consuming frame
PASS peer consumes one ready frame
PASS frame consumed once
PASS request peer close
PASS Qt survives peer close
PASS Qt receives queued click after peer close
PASS shutdown destroys Qt widget
PASS shutdown exactly once
POC-05 QT MODEL PASS 22 checks; peer simulated
POC-05 QT PARTIAL: 22/22 PASS (peer simulated; full gate PENDING)
RUNNER_EXIT=0
```
Avvisi non bloccanti: locale C convertito da Qt a C.UTF-8; due QFont::fromString Invalid description '(empty)'; diagnostica Qt6CTPlatformTheme. Primo tentativo bloccato per xvfb-run mancante, successiva esecuzione positiva.
 
## Decisione di stato
Adattatore sperimentale Qt reale + peer simulato: PASS parziale 22/22. Nessuna prova ChucK VM, GLFW/WebGPU, audio, input fisico, Windows o miniAudicle. Nessuna capacità R4/TGP aggiunta; non sommare automaticamente controlli delle versioni del modello. POC-05 completo PENDING, POC-06 bloccato.
Prossimo passo: identificare checkout ChuGL effettivo, verificare revisione e proporre integrazione cooperativa con autorizzazione separata per eventuali modifiche core/ChuGL. Conservare log locali in posizione persistente se possibile.
