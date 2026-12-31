# POC-05 M03 — Acquisizione non bloccante del frame
31 dicembre 2026. Archivio utente ChuGL-59e7d2ce.zip verificato: 1748 voci, test ZIP senza errori, commento Git 59e7d2ce33f213fffaa075e3e66d82ec45ad1cb8. Hash SHA256 app.cpp, ChuGL.cpp e sync.cpp identici a BASELINE-CHUGL.md.
Patch m03-sync.patch nel commit c1690867f007a1ef39975b8ad8b6df80bb6adb9d. Solo aggiunta dichiarazione e funzione Sync_TryConsumeUpdateDone; mutex try_to_lock, nessun consumo se conteso o non pronto, reset flag sotto lock. Standalone wait e signal invariati.
Test effettivo in container Linux GCC Debian 14.2.0-19, C++17 -Wall -Wextra -Wpedantic -Werror -pthread; harness con le tre funzioni estratte dal sync.cpp modificato, stato mutex/condition_variable/flag ricreato. Ripetizione con -fsanitize=address,undefined -g. Entrambe exit 0:
PASS empty
PASS ready
PASS consumed once
PASS existing coalescing preserved
PASS contended lock returns without waiting
PASS contention preserves pending frame
PASS standalone wait consumes signal
PASS 10000 acknowledged handoffs
M03 PASS 8 checks
Nessuna diagnostica sanitizer osservata. Non sono 16 controlli distinti. Nessuna compilazione ChuGL completa, nessun test GPU, audio, latenza o VM. try_lock può fallire anche senza contesa; nessuna garanzia di fairness, e la funzione non va usata in parallelo al consumer standalone. Nessun chiamante modificato ancora. La patch è conservata nel repo ChucK, non applicata al checkout ChuGL utente. Prossimo: separazione App::start/step/end e integrazione del consumer nel percorso condiviso, analizzando pacing, input, ImGui e shutdown. POC-05 PENDING, POC-06 bloccato; R4/TGP invariati.
