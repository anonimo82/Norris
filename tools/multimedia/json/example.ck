@import "./MediaArchive.ck";

// Run in a writable directory. Supply a fresh PNG filename for each run.
"frame.png" => string file;
if (me.args()) me.arg(0) => file;
RasterImage image;
MediaArchive project;
if (!image.importPixels(1,1,[10,20,30,255]) ||
    !project.snapshot("original",image) ||
    !image.setPixel(0,0,200,20,30,255) ||
    !project.reference("edit","RasterImage",file) || !image.save(file) ||
    !project.node("scene","Scene") ||
    !project.setProperty("scene","title","Two versions") ||
    !project.link("scene","before","original") ||
    !project.link("scene","after","edit")) {
    <<< "Could not create the archive. Use a fresh relative PNG filename." >>>;
    me.exit();
}

project.toJSON() => string json;
<<< json >>>;
MediaArchive copy;
RasterImage before, after;
if (copy.fromJSON(json) &&
    copy.restore(copy.target("scene","before"),"",before) &&
    copy.restore(copy.target("scene","after"),".",after)) {
    <<< copy.property("scene","title"), before.pixelAt(0,0,0), after.pixelAt(0,0,0) >>>;
} else <<< "Restore failed" >>>;
