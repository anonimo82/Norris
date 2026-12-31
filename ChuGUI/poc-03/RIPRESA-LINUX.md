# ChuGUI · Ripresa POC-03 Linux

Repository https://github.com/anonimo82/chuck/tree/chugui/poc-03-core-scope-ownership
Commit di riferimento c42049fdb979bec73e6995f6e93e1f6f97f013ee. Macrofase 11, BACK-009.
La cronologia CLI recuperata registra POC-01, 04 e 02 Linux CLI superati.
Il vecchio CHECKPOINT.md è storico. Consultare anche REFERENCE-CYCLES.txt e HEAP-LINUX.txt.

## Decisione ed esito

Superata la verifica differenziale Linux CLI concordata. Nessuna perdita progressiva o allo spegnimento attribuibile a ChuGUI osservata nei casi provati. Il criterio originale R1 di zero perdite di processo resta insoddisfatto. Tenere separata la gestione della memoria del core, inclusa la crescita fra VM consecutive. Non estendere il risultato a Windows UCRT64, miniAudicle o più VM. POC-05 non avviato. Prima di procedere controllare le dipendenze del piano R1 e registrare la deroga per Linux. Conservare il piano storico. Nessuna modifica al core in questa ripresa.

## Risultati riproducibili

Debian 13 x86-64, ChucK 1.5.6.0-dev ABI 10.2, make linux-alsa in copia separata, ALSA su PulseAudio null sink, Qt 6.8.2 xcb su Xvfb. Kit verificato, lifecycle.patch poi ownership.patch senza deferred.patch. Modulo compilato direttamente con g++ -O2 -std=c++17 -fPIC -shared, __CHUCK_CHUGIN__ e Qt6Widgets/Gui/Core. Nessuna prova audio fisica.

- LeakSanitizer senza soppressioni, uscita 23 in tutti i dieci casi. Base 206090 byte in 1915 allocazioni. Modulo caricato 206194 in 1917. LD_DEBUG=files identifica il delta di 96 e 8 byte in libgomp.so.1 agli offset 0xe364 e 0xe32c. Riprodotto con dlopen/dlclose di libgomp da sola.
- Identico script parametrico a 0, 1, 100, 300 cicli con e senza evento singolo. Tutte le otto prove producono 162991 byte in 1540 allocazioni, stessi 1491 gruppi di stack normalizzati a 12 frame. Ogni gruppo include ChucK, nessun frame ChuGUI, Qt o create_event_buffer rilevato. I totali dello script base e GUI non sono direttamente confrontabili.
- Senza LSan, due serie da 1200 cicli, 1200 finestre e dialoghi distrutti per serie, 22 descrittori a ogni campione, cali di heap di circa 102 kB ai cicli 500 e 1000 in entrambe. Chiusura Qt e rilascio hook riusciti.

Eseguire bash compare-linux-leaks.sh /percorso/chuck /directory/chugin-isolato da una cartella scrivibile, poi python3 audit-linux-leaks.py DIRECTORY_PRODOTTA. Per la prova lunga usare le stesse opzioni CLI senza LD_PRELOAD e LSAN_OPTIONS, con series.ck:1200:control e series.ck:1200 dalla directory prodotta. [Archivio delle evidenze](ChuGUI-evidenze.tar.gz) con log e controlli.
