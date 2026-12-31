# POC-05 M02 — Primo refactoring di App
31 dicembre 2026. Baseline ChuGL 59e7d2ce33f213fffaa075e3e66d82ec45ad1cb8. Branch ChucK sperimentale chugui/poc-05-cooperative-loop.
Patch m02-app.patch: 129fb99e43d68fa18d411b18aa9fc2ecde27da25, Git blob 3a47839bfadf197429e5d2249a31d3b0caccbb59. SHA256 patch b817a3abb029f066e7466d1a1c575de2128ed82dea12b1c602e47bed0f38f95b. app.cpp originale cc956ce29649918dc606b945d173d29485f48dbffae7932e6736198bff540d55; modificato 06afa81c81532ad06bca924051847fa201da3da5057cce8732903f6189e59865.
Estrazione prepareWindow (bool, conserva i ritorni anticipati originali) e standaloneFrame. App::start e App::end mantengono le responsabilità originali. Nessun cambiamento a _mainLoop, attesa, ImGui, pacing o cleanup. Non corregge i problemi preesistenti di cleanup dopo inizializzazione parziale.
 
## Evidenze effettive
git apply --check, applicazione, cmp con sorgente generato, git apply --reverse --check, ripristino, cmp con sorgente originale: exit 0. Ripetuta applicazione combinata M02 + M03 e ripristino con cmp dei due sorgenti: COMBINED_APPLY_REVERSE_PASS.
Test m02_frame_test.cpp: 39337da24a9f038c9a8b7f381fb62360e69dd5c5, blob locale 4d3976ed29d1be9108740ef01f0ff8124ce0f3a5; SHA256 80f9cb3a8ffb7721d48d0c3d7e183e94e69bde5cf820fabce8ef92915799fbbd. Funzione standaloneFrame estratta dal sorgente modificato; dipendenze simulate. GCC Debian 14.2.0-19, C++17 -Wall -Wextra -Wpedantic -Werror, esecuzione normale e con -fsanitize=address,undefined -g:
PASS first frame order
PASS initial metrics
PASS subsequent frame order
PASS elapsed metrics
M02 ISOLATED PASS 4 checks
Entrambe exit 0, nessuna diagnostica sanitizer osservata. Quattro controlli distinti ripetuti due volte. Nessuna compilazione ChuGL completa o prova di rendering.
 
## Prossimo gate
Implementare tick cooperativo separato che acquisisca il frame mediante M03 senza doppio consumo; pacing non bloccante; valutare esplicitamente semantica wait-for-input e ImGui prima di spostare gli eventi GLFW. Non si può garantire il progresso delle finestre GLFW senza frame pronto con questa patch. Il teardown condiviso richiede quiescenza e ownership. Nessuna modifica effettiva al checkout utente, core ChucK, TGP o branch precedente. M02 parziale, M03 isolato, POC-05 PENDING, POC-06 bloccato; Windows/miniAudicle PENDING.