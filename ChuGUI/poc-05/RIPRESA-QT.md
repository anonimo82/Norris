# POC-05 — Ripresa validazione Qt Linux
31 dicembre 2026. Sorgente Qt: c5551bdd33d543f6587998757076616ee3a084e9. Runner: f8ca4f73ee6585b6984f8246ed14bb1b667e8692.

## Esecuzione locale
Nel checkout anonimo82/chuck sul branch chugui/poc-03-core-scope-ownership, controllare git status e aggiornare con git pull --ff-only origin chugui/poc-03-core-scope-ownership solo se l'albero di lavoro è pulito. Dalla radice:
```sh
bash ChuGUI/poc-05/run-qt-linux.sh
```
Dipendenze Linux Debian/SparkyLinux: g++, pkg-config, qt6-base-dev, xvfb, xauth, git, coreutils. Installare eventualmente i pacchetti mancanti solo con autorizzazione locale. Nessuna installazione automatica da parte del runner. X11/xcb esplicito, nessun fallback automatico. Conservare la directory Evidence directory indicata dallo script, inclusi run.log, qt.log se presente, exit-code.txt, e comunicare l'esito.

## Stato effettivo
Runner sottoposto a bash -n con esito positivo. Avvio effettivo nel container Linux ChatGPT con GCC Debian 14.2.0-19: prerequisito Qt6Widgets non disponibile tramite pkg-config; uscita 1. Nessuna compilazione o esecuzione del sorgente Qt. Il conteggio atteso 22 deriva dall'ispezione del sorgente (12 controlli scenario Qt chiuso per primo, 10 scenario peer chiuso per primo); non è un risultato misurato.
Il runner verifica il conteggio dei marker PASS, l'unico marker finale e l'uscita zero. Timeout 120 s compilazione e 30 s esecuzione. Registra versione Qt, commit, stato Git e hash sorgente/script dopo il controllo delle dipendenze.
Atteso, non ancora ottenuto: POC-05 QT PARTIAL: 22/22 PASS (peer simulated; full gate PENDING).
 
## Limiti
Qt Widgets reale, peer ancora simulato. Nessun ChucK, GLFW, WebGPU o test audio. POC-05 completo PENDING, POC-06 bloccato; Windows e miniAudicle PENDING. La validazione Qt effettiva richiede un ambiente locale dotato delle dipendenze. Nessuna modifica core/ChuGL o ai registri The Great Project; nessuna sovrascrittura storica.
