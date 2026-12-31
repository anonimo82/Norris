# ChuGUI — Deroga POC-03 Linux CLI
Data: 31 dicembre 2026. Riferimento: BACK-009, piano R1 ratificato, commit f2b4ce33ff6c499b0726049c7914dd31e660dba6.
 
## Approvazione esplicita
«Approvo integralmente la deroga POC-03 per Linux CLI. Registrala nel repository e procediamo con la preparazione del POC-05.»

## Ambito e decisione
- Lifecycle ChuGUI Linux CLI: accettato secondo la verifica differenziale documentata in RIPRESA-LINUX.md e ChuGUI-evidenze.tar.gz.
- Nessuna perdita progressiva o allo spegnimento attribuibile a ChuGUI osservata nei casi provati. Non si dichiara assenza assoluta di perdite dell'intero processo.
- I residui e la crescita fra VM consecutive del core ChucK rimangono un problema separato, non risolto né certificato. Nessuna estensione del risultato a più VM, Windows UCRT64 o miniAudicle.
- Prosecuzione della preparazione POC-05 Linux CLI autorizzata; il prerequisito POC-03 è soddisfatto esclusivamente per questo percorso sperimentale tramite deroga. Il gate primario Windows e la certificazione integrale R1 restano PENDING.
- Nessuna capacità atomica R4 viene dichiarata validata. Nessuna modifica alle 245 decisioni numerate, al grafo, agli ID o ai registri The Great Project. Il piano storico resta intatto.
- POC-05 deve verificare unico coordinatore hook, avanzamento Qt e GLFW/WebGPU reale, GG.nextFrame non bloccante e chiusura indipendente. miniAudicle richiede verifica ABI e riuso dell'event loop e QApplication compatibili. Nessun fallback automatico. Eventuali modifiche core o ChuGL richiedono approvazione separata; codice, compilazione e runtime tramite Codex.
 
## Tracciabilità
RIPRESA-LINUX.md, REFERENCE-CYCLES.txt, HEAP-LINUX.txt, ESITO.txt, ChuGUI-evidenze.tar.gz; piano_PR.csv e grafo_dipendenze.csv nel pacchetto ChuGUI_PLAN_R1.zip confermano POC-03 -> POC-05 -> POC-06.
