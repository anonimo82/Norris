# ChuGUI — POC-05 preparazione
31 dicembre 2026. Baseline ChucK e432779ad3f5f66a97383e709c042385e700555b. POC-03 Linux accettato con deroga (../poc-03/DEROGA-LINUX.md). Windows primario PENDING.

## Modalità operativa aggiornata
L'utente autorizza lo sviluppo direttamente tramite GitHub in chat, sostituendo il vincolo Codex esclusivo. Restano autorizzazioni separate per modifiche al core ChucK/ChuGL, sovrascritture e apertura PR; test locali effettivi e registri persistenti. Piano storico invariato.

## Ricognizione
ChucK: src/core/chuck.cpp:1629 setMainThreadHook sostituisce m_hook; src/core/chuck_dl.cpp:1568–1579 activate/deactivate impostano/azzerano senza verifica proprietario; src/host/chuck_main.cpp:1659–1686 richiama un solo hook e quit. Silent non esegue il loop GUI.
ChuGL riferimento pubblico ccrma/chugl 9e5eceda4786520ff79f80482ecb1b53c4ae1702, src/app.cpp blob 90feb028fa22b78bdf23f5711fca0f2d7007d80d. La copia locale 59e7d2ce citata dal POC-01 non è disponibile nel repository pubblico; confronto effettivo ancora pendente.
- src/ChuGL.cpp:64–95: App::start bloccante; alla chiusura remove_all_shreds, incompatibile con BACK-009 in modalità condivisa; quit non libera tutti i componenti per rischio race.
- src/ChuGL.cpp:367–378: attivazione hook al primo nextFrame; rischio attesa indefinita di shred registrato.
- src/app.cpp:504–526: loop e pacing proprietari; 573 attesa sincronizzazione; 618–622 GLFW wait/poll.
- src/sync.cpp:634–646: condition_variable e consumo shouldRender. Non sostituire con polling non sincronizzato.

## Proposta sperimentale, non ratifica
Un solo hook host, due client cooperativi sul thread principale. Stato per client (inattivo, attivo, chiusura richiesta, chiuso); tick Qt anche in assenza di frame ChuGL. Separare init, step e shutdown ChuGL. Tentativo non bloccante di acquisizione del diritto al frame preservando lock e semantica shouldRender; se non pronto, restituire il controllo senza consumare il frame. Sostituire attese GLFW e pacing bloccanti solo nel percorso condiviso; misurare anche presentazione WebGPU, queue drain e lock. Chiusura indipendente, risveglio/annullamento delle attese degli shred grafici propri senza rimuovere shred estranei; teardown dopo quiescenza del produttore. Preservare modalità standalone e ABI; nessun fallback automatico. Non si presume che la semplice divisione in tick risolva i blocchi GPU.
 
## Gate
Prima prototipo astratto isolato senza modifiche core/ChuGL: registrazione, fair progress, client non pronto, chiusura in entrambi gli ordini, shutdown idempotente. Non equivale a POC-05 PASS. Poi acquisire revisione ChuGL effettiva, proporre modifiche per approvazione separata. Prova reale Qt + GLFW/WebGPU, nextFrame, audio/shred estranei, regressioni POC precedenti, evidenze per host. miniAudicle e Windows separati. POC-06 bloccato fino a POC-05 accettato per il percorso pertinente. Nessuna capacità R4 validata.
