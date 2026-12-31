# POC-05 M02 — Tick cooperativo
31 dicembre 2026. Baseline ChuGL 59e7d2ce33f213fffaa075e3e66d82ec45ad1cb8. Dipende da m02-app.patch e m03-sync.patch.
Patch m02-cooperative-tick.patch commit aac5021b8ddc454c8b60bdf126aeb379a6c7da85, SHA256 locale 0b5511ab72f00385d27d151c8d149f842f64e2c04835288bf8bd35a843392a3a.
Harness m02_tick_test.cpp commit 8d4f452d0a0f3c641cd49f30885fd46104c11776, SHA256 locale 60216a1416e1e720781c97db5d4399a03ae6a68c8176e0e0305c69fd671f5a36.
Patch applicata e invertita sulla copia app.cpp post-M02: PATCH_ROUNDTRIP_PASS.
GCC Debian 14.2.0-19, C++17 -Wall -Wextra -Wpedantic -Werror, esecuzione normale e ASan+UBSan. Entrambe exit 0, nessuna diagnostica sanitizer osservata.
PASS unavailable
PASS consume once
PASS pacing preserves frame
PASS deadline
PASS fps change
PASS unlimited
PASS unsupported wait preserves frame
PASS closing
PASS no window
M02 TICK PASS 9 checks
Harness contiene il tick estratto, dipendenze simulate. Nove controlli distinti ripetuti due volte.
 
## Contratto e limiti
Tick solo dopo prepareWindow riuscita, thread principale. Pacing basato su glfwGetTime e FPS attuale, nessun sleep esplicito, nessun doppio consumo del segnale. Modalità standalone conserva il percorso bloccante. Wait-for-input non supportato: restituisce stato esplicito prima del consumo, non applica fallback. Se richiesto da un comando durante un frame, il tick successivo restituisce unsupported_input_wait; il chiamante dovrà gestire l'arresto coordinato. Nessun polling GLFW durante idle, quindi la chiusura nativa può non essere rilevata fino al prossimo frame. M04 deve risolvere la sicurezza dei callback ImGui; non chiamare glfwPollEvents arbitrariamente. Il rendering, code e driver GPU possono ancora bloccare. Nessuna compilazione ChuGL completa, nessun chiamante VM, nessun teardown condiviso. Patch pubblicata nel repo ChucK, non applicata al checkout utente. POC-05 PENDING; POC-06 bloccato; R1 e TGP invariati. Prossimo: M04, M05 e integrazione M01, poi build e test reali.