GText label --> GG.scene();
label.size(.2);
for (string face : ["cousine-regular","karla-regular","proggy-tiny","proggy-clean"]) {
    label.font("chugl:" + face);
    label.text("ChuGL " + face);
    repeat(8) GG.nextFrame() => now;
    <<< "STAGE2_FRAME", face >>>;
}
<<< "STAGE2_DONE" >>>;
