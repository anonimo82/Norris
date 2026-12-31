# POC-05 — Modello isolato V2
31 dicembre 2026. Sorgente 930c82d980610932188a20fb902b09d0f14c2497. V1 conservata.
Linux isolato ChatGPT, GCC Debian 14.2.0-19, C++17.
Comandi effettivamente eseguiti sul sorgente locale corrispondente:
```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -pthread coordinator_v2_test.cpp -o /tmp/poc05v2
/tmp/poc05v2
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -pthread -fsanitize=address,undefined -g coordinator_v2_test.cpp -o /tmp/poc05v2san
/tmp/poc05v2san
```
Entrambe le esecuzioni: POC-05 MODEL V2 PASS 25 checks. Exit 0; nessuna diagnostica sanitizer osservata.
Contratto sperimentale: token generazionale per slot; riapertura solo dopo chiusura riuscita; stato failed dopo eccezione tick/stop; tentativo teardown una volta; shutdown richiesto nel callback differito fino al ritorno; gli altri client non vengono saltati per eccezioni ordinarie.
Limiti: non è garantito il rilascio risorse se stop lancia; nessuna riapertura da failed, nessun recupero automatico. Solo chiamate owner-thread, nessun canale VM, callback cooperative simulate, nessuna garanzia di latenza, niente Qt/GLFW/WebGPU reali. Non equivale a POC-05 PASS. Non sommare i 25 controlli ai 19 V1 come copertura atomica; ASan/UBSan ripetono gli stessi controlli.
Prossimo: verificare disponibilità toolchain GUI e revisione ChuGL reale; prototipo adapter Qt isolato se disponibile; proposta separata modifiche core/ChuGL. Windows, miniAudicle e POC-06 restano pendenti. Nessuna modifica core/ChuGL/TGP.
