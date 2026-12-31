# ChuGUI / Norris — decisioni del 31 dicembre 2026

## Decisioni approvate
1. ChuGUI supporta formattazione del testo e visualizzazione raster, limitatamente alla presentazione. Formati/stili del testo, colori, allineamento, interlinea, testo multilinea e rich text; immagini raster anche in memoria, trasparenza, ridimensionamento visivo, zoom e scorrimento. Nessun filtro, modifica pixel, conversione o esportazione raster in ChuGUI: elaborazione di competenza del Grande Progetto. Riconciliare prima con le 803 capacità atomiche R1, senza duplicazioni; elenco indicativo da mappare, non nuovi ID ratificati.
2. Norris: futuro monorepository di ChucK, ChuGL, ChuGUI, miniAudicle e The Great Project. Conservare modularità, compilazione separata ove possibile, cronologie Git, licenze e attribuzioni. Compilazione e test integrati, versionamento coordinato. Struttura cartelle e modalità di importazione da progettare; preservare repository originali. Migrazione quando tecnicamente possibile, preferibilmente dopo i POC e prima dell'implementazione massiva ChuGUI. Preavviso e approvazione operativa separata prima della migrazione; nessuna creazione/rinomina/merge immediati.
3. Confermata decisione permanente di eliminazione integrale Dear ImGui da ChuGL: nessun fallback, opzione o compatibilità API ImGui; GUI di competenza ChuGUI, preservare grafica non ImGui e affrontare problemi caso per caso. Buffer M04 storico accantonato. Riferimento DECISIONE-RIMOZIONE-IMGUI.md.

## Sequenza concordata
- Completare rimozione ImGui.
- Completare POC-05 e POC rimanenti.
- Riconciliare capacità testuali e raster con R1.
- Pianificare e migrare verso Norris previa approvazione.
- Implementare funzionalità pianificate.

## Checkpoint
ChucK branch chugui/poc-05-cooperative-loop; ChuGL baseline 59e7d2ce33f213fffaa075e3e66d82ec45ad1cb8. Validazioni locali riferite dall'utente: Qt 22/22, Qt/GLFW 7/7; integrazione completa POC-05 pendente, POC-06 bloccato. Rimozione ImGui sperimentale in corso; stage 1 archiviato in GitHub (001796531b8d09e14d205487b0cd3a14f0001a11); stage 2 precedentemente riferito come patch in Biblioteca, da verificare separatamente. Compilazione completa e regressioni WebGPU pendenti. Nessuna nuova certificazione in questo checkpoint. R1 invariato (87 DED, 30 CAP, 803 capacità, 245 decisioni, 139 PR, 511 relazioni); nessun nuovo identificatore canonico assegnato. Windows/miniAudicle pendenti. Nessuna sovrascrittura, nessun merge o PR.
