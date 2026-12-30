@import "./ProjectJSON.ck";

// The graph uses the same audio ID twice and two independent images with
// identical bytes. Payload compaction must preserve both distinctions.
ProjectJSON project, restored;
AudioBuffer samples;
MediaTimelineSession sound;
check(samples.importSamples(48000,1,[0.25,-0.5,0.75,1.0]) && samples.saveBackup("take.wav"));
check(sound.create(48000,2,480,127.125) && project.data.reference("audio","AudioBuffer","take.wav"));
sound.audio << samples << samples;
check(project.bind(samples,"audio"));
fun int populate(MediaTimelineSession session) {
    for(0=>int i;i<32;i++) {
        if(session.addTrack(1,0)!=i) return 0;
        for(0=>int j;j<32;j++) {
            if(session.addRegion(i,j%2,0,j*4,4)!=j) return 0;
            (i+j)/64.0=>session.tracks[i].selected().at(j).gain;
        }
    }
    return 1;
}
check(populate(sound) && project.putSession("sound",sound));
MediaClipCue cue;
check(cue.bind(sound,31,1,1,2,480) && project.putCue("cue",cue,"sound"));
RasterImage frame;
VideoTimeline child,video;
check(frame.create(8,4) && frame.fill(30,60,90,255) && child.create(8,4,25,1,1,1,0));
check(child.sequence([frame,frame])==0 && child.addTrack()==0 && child.place(0,0,0,0,2)==0);
check(video.create(8,4,25,1,1,1,0) && video.nest(child)==0 && video.nest(child)==1);
check(video.addTrack()==0 && video.place(0,0,0,0,2)==0 && video.place(0,1,0,2,2)==1);
check(project.putVideo("video",video) && project.data.link("video","cue","cue"));
check(project.data.compact() && project.data.saveGzip("mixed.gz") && restored.data.loadGzip("mixed.gz"));
check(restored.session("sound","missing")==null && restored.clipCue("cue","missing")==null);
restored.session("sound",".") @=> MediaTimelineSession copy;
check(copy!=null && copy.audio.size()==2 && copy.audio[0]==copy.audio[1] && copy.audio[0]!=samples);
if(copy==null) me.exit();
check(restored.clipCue(restored.data.target("video","cue"),copy).session==copy);
fun int compare(MediaTimelineSession a,MediaTimelineSession b) {
    if(a.tempo!=b.tempo || a.tracks.size()!=b.tracks.size()) return 0;
    for(0=>int i;i<a.tracks.size();i++) {
        a.tracks[i].selected() @=> MediaTimelinePlaylist x;
        b.tracks[i].selected() @=> MediaTimelinePlaylist y;
        if(x.regions.size()!=y.regions.size()) return 0;
        for(0=>int j;j<x.regions.size();j++) {
            x.at(j) @=> MediaTimelineRegion p;
            y.at(j) @=> MediaTimelineRegion q;
            if(p.gain!=q.gain || p.start!=q.start || p.length!=q.length ||
               p.source!=q.source || p.offset!=q.offset) return 0;
        }
    }
    return 1;
}
check(compare(sound,copy));
check(copy.audio[0].setSample(0,0,0.125) && copy.audio[1].sampleAt(0,0)==0.125 && samples.sampleAt(0,0)==0.25);
restored.video("video","") @=> VideoTimeline edit;
check(edit!=null && edit.sources[0].nested==edit.sources[1].nested);
if(edit==null) me.exit();
edit.sources[0].nested $ VideoTimeline @=> VideoTimeline nested;
check(nested.sources[0].frames[0]!=nested.sources[0].frames[1]);
RasterImage before,after;
check(video.render(3,0,before) && edit.render(3,0,after) && before.pixelAt(0,0,2)==after.pixelAt(0,0,2));
check(nested.sources[0].frames[0].fill(200,0,0,255) && edit.render(2,0,after) && after.pixelAt(0,0,0)==200);
check(edit.render(3,0,after) && after.pixelAt(0,0,0)==30);
check(restored.data.link("sound","audio.0","video") && restored.session("sound",".")==null);
check(restored.data.link("sound","audio.0","audio") && restored.data.setProperty("sound","track.0.0.0.length","5")
      && restored.session("sound",".")==null && compare(sound,copy));

// A failed staged write must not introduce the root or orphan assets.
project.data.count()=>int total;
MediaTimelineSession broken;
check(broken.create(48000,2,480,120) && broken.addAudio(samples)==0);
AudioBuffer empty;
broken.audio << empty;
check(!project.putSession("broken",broken) && project.data.count()==total && project.data.kind("broken")=="");
check(!project.putSession("uninitialized",new MediaTimelineSession) && project.data.count()==total);
check(!project.putVideo("blank",new VideoTimeline) && project.data.count()==total);
VideoTimeline ambiguous;
check(ambiguous.create(8,4,25,1,1,1,0) && ambiguous.nest(child)==0);
ambiguous.sources[0].frames << frame;
check(!project.putVideo("ambiguous",ambiguous) && project.data.count()==total);
ProjectJSON wrongMode;
check(wrongMode.data.load("payload-nodes.json"));
check(wrongMode.session("sound",".")==null);
check(wrongMode.video("video",".")==null);
check(wrongMode.mixer("desk",".")==null);
