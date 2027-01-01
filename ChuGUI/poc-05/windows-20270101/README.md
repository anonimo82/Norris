# Ripresa Linux dopo Windows | POC-05 | 2027-01-01

STAGE2-2027-01-01.md aggiorna RIPRESA-2027-01-01.md. La patch originale è stata recuperata. evidence.txt contiene estratti Windows CLI, i log integrali restano locali. I percorsi locali dei checkpoint si riferiscono alla macchina Windows.

## Ricostruzione

Da Bash nella radice di anonimo82/chuck sul branch chugui/poc-05-cooperative-loop, con il backend Linux originale presente, eseguire in una subshell. Il worktree di destinazione e il branch devono essere nuovi. Se manca il commit, consultare tools/multimedia/model/chugl-backend e il checkpoint di recupero prima di procedere.

~~~bash
(
set -eu
p="$PWD/ChuGUI/poc-05"
d="$p/windows-20270101"
base=59e7d2ce33f213fffaa075e3e66d82ec45ad1cb8
out="$PWD/.project-local/poc05-linux-stage2"
echo "17bbc3814531140feec582613533ac580f3132e85c1010505bc9c20d77d0f319  $p/poc05-remove-imgui-stage2.patch" | sha256sum -c -
git -C .project-local/chugl-backend worktree add -b chugui/poc-05-linux-stage2 "$out" "$base"
cd "$out"
python3 "$p/remove_imgui_stage1.py"
git apply "$d/m02-app.stage1.patch"
git apply "$p/m03-sync.patch"
git apply "$d/m02-cooperative-tick.stage1.patch"
git apply "$p/poc05-remove-imgui-stage2.patch"
sha256sum -c "$d/combined.sha256"
git diff --check
git status --short
)
~~~

Le due varianti M02 sostituiscono le originali in questa sequenza. Non riapplicarle. Il decoder src/core/embedded_font_decode.h è nuovo e non tracciato. Prima verifica Windows su copia parziale inconcludente, secondo tentativo su file già modificato respinto. Ripetizione in repository isolato pulito con i file di base e confronto binario riuscito su tutti i nove file. Nessuna esecuzione Linux in questa sessione.

## Prove da ripetere

Per stage2-font.cpp compilare con C++17, include src del worktree modificato e pkg-config --cflags --libs freetype2. Eseguire da una directory di prova con ../baseline collegata al checkout originale per il confronto dei TTF. Per la CLI isolare la ricerca chugin alla nuova build. stage2-ui.ck deve fallire con UI non definita. stage2-gtext.ck richiede la CLI real-time, quattro marcatori STAGE2_FRAME e STAGE2_DONE. Su Windows --silent è andato in timeout anche sulla baseline.

Verificare resa visiva, regressioni standalone e TGP, rimozione dei residui e integrazione cooperativa. POC-05 aperto, POC-06 bloccato.
