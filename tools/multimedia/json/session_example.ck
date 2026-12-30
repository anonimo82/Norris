@import "./ProjectJSON.ck";

// Run in a writable directory with a fresh archive filename.
"session.json.gz" => string file;
if(me.args()) me.arg(0) => file;
ProjectJSON project, loaded;
MediaTimelineSession source;
AudioBuffer samples;
MediaClipCue cue;
if(!source.create(48000, 2, 480, 120) ||
   !samples.importSamples(48000, 1, [0.25, 0.5, 0.75, 1.0]) ||
   source.addAudio(samples)!=0 || source.addTrack(1, 0)!=0 ||
   source.addRegion(0, 0, 0, 12, 4)!=0 || !cue.bind(source, 0, 0, 0, 4, 480) ||
   !project.putSession("take", source) || !project.putCue("cue", cue, "take") ||
   !project.data.saveGzip(file)) {
    <<< "Could not save session. Choose a new filename." >>>;
    me.exit();
}
if(!loaded.data.loadGzip(file)) {
    <<< "Could not open session." >>>;
    me.exit();
}
// Supply the same restored session to every cue that should follow its edits.
loaded.session(loaded.data.target("cue","session"),"") @=> MediaTimelineSession take;
loaded.clipCue("cue",take) @=> MediaClipCue copy;
if(take==null || copy==null || !take.audio[0].setSample(0,0,0.125)) {
    <<< "Could not reconstruct session." >>>;
    me.exit();
}
<<< "Original and edited sample", source.audio[0].sampleAt(0,0),
    copy.session.audio[copy.source].sampleAt(0,0) >>>;
