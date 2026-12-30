@import "MediaTransport";
MediaJSON archive;
check(archive.load("boundary.json") && archive.count()==4096);
check(!archive.node("extra","binary") && !archive.setProperty("0","extra","x"));
check(archive.setProperty("0","0","replacement") && archive.save("boundary-out.json"));
fun int intact(MediaJSON value) {
    return value.count()==4096 && value.property("0","0")=="replacement";
}
check(!archive.load("extra-resource.json") && intact(archive));
check(!archive.load("extra-field.json") && intact(archive));
check(!archive.load("oversized.json") && intact(archive));
check(!archive.loadGzip("joined.gz") && intact(archive));
check(!archive.loadGzip("bad-crc.gz") && intact(archive));
check(!archive.load("shared-chain.json") && intact(archive));
check(!archive.load("shared-path.json") && intact(archive));
check(!archive.load("old-schema.json") && intact(archive));
check(!archive.load("duplicate-id.json") && intact(archive));
check(!archive.load("duplicate-key.json") && intact(archive));
check(!archive.load("escaped-zero.json") && intact(archive));
check(!archive.load("split-unicode.json") && intact(archive));
check(!archive.load("long-id.json") && intact(archive));
check(archive.load("max-id.json") && archive.count()==1);
check(archive.embedFile("big","binary","large.bin") && archive.byteCount("big")==50331649);
check(archive.saveGzip("large.gz") && archive.load("max-id.json"));
check(archive.loadGzip("large.gz") && archive.extract("big","copy.bin"));
