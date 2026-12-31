# POC-05 M01 — Mailbox sperimentale
31 dicembre 2026. Branch chugui/poc-05-cooperative-loop. Approvazione: 5addc8e1172cc63f05273c8d8887395cbfd5ecb3.
 
## Evidenze
Sorgenti testati e pubblicati: poc05_hook_mailbox.h (2d8a157f68025769f68f34e582b80c9bd6535d7e), hook_mailbox_test.cpp (f5a6be65ad302e4041267423fdc4b894b0b88c80).
SHA256 locali:
- header 3176dc061ee442ae587a09333f273107c7b9c7f8382d834e893bbb5885cbab64
- test 35d8e52249a5fe753583ec32288d7e912e2365b5bb71cab970793d7ba2aee7f9
Git blob SHA verificati sul repository e sui file locali: 7efbe6c9e7f961f3ee3e257f7a0be03910650179 e a9cdf129ceeda16cda2049235899c895a8f94b97.
GCC Debian 14.2.0-19, Linux x86_64, C++17.
```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -pthread hook_mailbox_test.cpp -o mailbox-test
./mailbox-test
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -pthread -fsanitize=address,undefined -g hook_mailbox_test.cpp -o mailbox-test-san
./mailbox-test-san
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -pthread -fsanitize=thread -g hook_mailbox_test.cpp -o mailbox-test-tsan
./mailbox-test-tsan
```
Tutte e tre le esecuzioni: POC-05 M01 MAILBOX PASS 12 checks, exit 0. Nessuna diagnostica sanitizer osservata. Ogni esecuzione include 1000 scenari concorrenti; gli stessi 12 controlli sono ripetuti in tre configurazioni, non 36 controlli distinti.

## Contratto e limiti
Due slot fissi, stato atomico a 32 bit lock-free verificato a compilazione. Attivazione e ritiro monotono; dopo ritiro non si riattiva lo slot, dopo stop globale nessun client è attivo. Riapertura di finestre appartiene al client. Il produttore non alloca né invoca callback GUI. Lock-free non implica wait-free, latenza audio garantita o assenza universale di race. Il ritiro non è una barriera di quiescenza: un tick già in corso può proseguire. Lifetime degli hook e arresto dei produttori richiedono un contratto separato. Nessun puntatore ChucK, Qt o ChuGL nel test. Nessun collegamento al core, nessuna modifica ABI, nessuna modifica a sorgenti esistenti o TGP.

## Prossimo gate
Acquisire sorgenti completi ChuGL effettivi dalla revisione 59e7d2ce33f213fffaa075e3e66d82ec45ad1cb8. I soli frammenti grep non consentono patch affidabili per ciclo, sincronizzazione e shutdown. Un archivio Git dei sorgenti src esclusa vendor è sufficiente per la prima revisione; non include .git, configurazioni locali o file non tracciati. Non pubblicare automaticamente codice locale in altri repository. Core e ChuGL sperimentali autorizzati, merge/PR non autorizzati. POC-05 completo PENDING, POC-06 bloccato; 4/8 POC Linux accettati, 0/8 Windows certificati. Nessun incremento R4/TGP.
