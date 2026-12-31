# POC-05 — Baseline ChuGL effettiva
31 dicembre 2026. Evidenza di sola lettura trasmessa dall'utente dopo inspect-chugl-linux.sh (6674cf23e0c00ed9ef796c02bcbd9a8412c49880).
Checkout .project-local/chugl-backend, branch feature/bld-30-41, HEAD 59e7d2ce33f213fffaa075e3e66d82ec45ad1cb8. Revisione storica presente e coincidente con HEAD; status e diff dei tre sorgenti senza modifiche riportate.
SHA256:
- src/app.cpp cc956ce29649918dc606b945d173d29485f48dbffae7932e6736198bff540d55
- src/ChuGL.cpp 259bf39585501b395e7e22576c791d95322fd17607b4aca373637ad94c26a787
- src/sync.cpp 435a495dd41268dbb10f54259eb9ffb63aadab0923028e565eb9bb0a4506d3cc

## Riscontri
app.cpp:450 poll iniziale; 501–526 loop e pacing; 573 Sync_WaitOnUpdateDone; 618–622 attese GLFW e poll; 705 broadcast NEXT_FRAME; 1287 WINDOW_CLOSE; 1707 reinit stepper.
ChuGL.cpp:70–78 init/start bloccante/remove_all_shreds/end; 347 confronto shred; 368–379 attivazione hook e rischio attesa indefinita; 424 Sync_SignalUpdateDone; 1317 create_main_thread_hook.
sync.cpp:42 registeredShreds; 49–50 condition variable/shouldRender; 634–646 wait, consumo e signal.
I siti corrispondono alla ricognizione pubblica, ma non è stata verificata l'identità integrale dei sorgenti. Nessuna prova runtime.

## Proposta per approvazione separata
Solo percorso sperimentale condiviso Linux CLI, su copie/branch isolati e con precondizioni di revisione/hash. Conservare il percorso standalone e ABI esistente. Analizzare prima i sorgenti completi, inclusi header, shutdown, callback e build, non applicare sostituzioni cieche per numero di riga.
1. Core ChucK: valutare un coordinatore unico compatibile con API hook esistenti, proprietà e disattivazione verificabili, lifetime e sincronizzazione fra VM e host; non introdurre attese GUI sul thread audio.
2. ChuGL: separare init/step/end nel percorso condiviso, mantenere il protocollo di frame e usare acquisizione non bloccante del diritto al frame; gestire input/pacing e progressione Qt senza attendere frame. Non presumere che lock, presentazione GPU o code siano non bloccanti.
3. Shutdown condiviso: rimuovere soltanto gli shred grafici propri se necessario e secondo ownership verificata, mai remove_all_shreds per chiusura del solo client. Quiescenza dei produttori prima della distruzione; trattare eventi e callback pendenti.
4. Verifiche: entrambe le sequenze di avvio e chiusura, Qt durante frame non pronto, rendering WebGPU effettivo, GG.nextFrame e shred audio indipendenti, shutdown host, regressioni ChucK/POC precedenti e standalone ChuGL.
5. Conservare evidenze e stato per host. Windows/miniAudicle non certificati da Linux. Nessun fallback automatico. POC-06 resta bloccato.

Stato: baseline identificata; proposta non ancora approvata; nessun sorgente modificato. Serve acquisire sorgenti completi effettivi (tramite copia o repository accessibile) e autorizzazione esplicita distinta per core e ChuGL prima di applicare modifiche.
