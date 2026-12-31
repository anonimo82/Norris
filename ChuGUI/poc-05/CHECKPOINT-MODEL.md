# POC-05 — Modello cooperativo isolato
31 dicembre 2026. Sorgente commit 666383b22e048283dbefe032da056513a7973644.
Ambiente Linux isolato ChatGPT, GCC Debian 14.2.0-19, C++17.
Eseguiti realmente:
```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -pthread coordinator_test.cpp -o /tmp/poc05-test
/tmp/poc05-test
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -pthread -fsanitize=address,undefined -g coordinator_test.cpp -o /tmp/poc05-test-san
/tmp/poc05-test-san
```
Entrambe le esecuzioni: POC-05 MODEL PASS 19/19 (no Qt/GLFW/WebGPU/VM).
Nessun errore sanitizer osservato. Questi sono gli stessi 19 controlli ripetuti in due configurazioni, non 38 capacità o test cumulativi R4/TGP.
Verifiche: progresso a frame non pronto, consumo singolo del frame simulato, chiusura in entrambi gli ordini, arresto idempotente, rifiuto duplicati, ricorsione, thread estraneo e registrazione dopo shutdown.
Limiti: callback cooperative simulate, nessuna garanzia di latenza o fairness con callback bloccanti; nessuna integrazione reale, nessuna sincronizzazione VM, nessun test di errori durante teardown o riapertura di client. Nessuna modifica core/ChuGL. Il gate POC-05 resta PENDING e POC-06 bloccato. Prossimo: rafforzare il contratto di errore e acquisire la revisione ChuGL effettiva prima della proposta di integrazione.
