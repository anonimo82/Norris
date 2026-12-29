@import "../audio/AudioWaveChain.ck";
@import "../video/VideoFrameChain.ck";
@import "../midi/MediaMidiPatch.ck";
@import "../midi/MediaClipCue.ck";
@import "../music/MusicScoreXml.ck";
@import "./TimelineJSON.ck";
@import "../audio/AudioWaveProject.ck";
@import "../audio/AudioWaveFileExport.ck";
@import "../midi/MediaAutomationLane.ck";
@import "../midi/MediaMetronome.ck";
@import "../midi/MediaMidiScale.ck";
@import "../midi/MediaTimeAnchor.ck";
@import "../midi/MediaTimecode.ck";
@import "../midi/MediaTimelineStems.ck";
@import "../midi/MediaTimelineVideo.ck";
@import "../midi/MediaMixerGroup.ck";
@import "../midi/MediaMixerScene.ck";
@import "../model/ModelClipLibrary.ck";
@import "../model/ModelClipSchedule.ck";
@import "../text/TextFolioIndex.ck";
@import "../text/TextFolioNotes.ck";
@import "../text/TextFolioPalette.ck";
@import "../text/TextFolioImage.ck";
@import "../video/VideoCaptionCue.ck";

// A writer owns a staged archive. Readers never modify the caller's archive.
class ProjectRecord {
    MediaArchive @ archive;
    string id;
    int failed;
    Object @ objects[0];
    string ids[0];

    fun int begin(TimelineJSON project, string name, string kind) {
        new MediaArchive @=> archive;
        name=>id;
        if(!archive.fromJSON(project.data.toJSON()) || !archive.node(id,kind+"/1")) return 0;
        for(0=>int i;i<project.refs.size();i++) {
            if(!project.compatibleBinding(project.bindings[i],project.refs[i])) return 0;
            objects << project.bindings[i];
            ids << project.refs[i];
        }
        return 1;
    }
    fun int open(MediaArchive source, string name, string kind) {
        source @=> archive;
        name=>id;
        return archive.kind(id)==kind+"/1" && archive.mode(id)=="NODE";
    }
    fun int commit(TimelineJSON project) {
        if(failed) return 0;
        archive @=> project.data;
        return 1;
    }
    fun void put(string key, string value) {
        if(value==null || !archive.setProperty(id,key,value)) 1=>failed;
    }
    fun void put(string key, int value) { put(key,Std.itoa(value)); }
    fun void put(string key, float value) {
        if(!archive.setReal(id,key,value)) 1=>failed;
    }
    fun string text(string key) { return archive.property(id,key); }
    fun int number(string key, int lo, int hi) {
        text(key)=>string s;
        // Std.atoi uses a signed 32-bit conversion, but dither seeds can be unsigned.
        if(!s.length() || s.length()>11) { 1=>failed; return lo; }
        (s.charAt(0)==45)=>int negative;
        0=>int n;
        for(negative=>int i;i<s.length();i++) {
            s.charAt(i)-48=>int digit;
            if(digit<0 || digit>9) { 1=>failed; return lo; }
            n*10+digit=>n;
        }
        if(negative) -n=>n;
        if(Std.itoa(n)!=s || n<lo || n>hi) { 1=>failed; return lo; }
        return n;
    }
    fun int count(string key, int hi) { return number(key,0,hi); }
    fun float real(string key) {
        archive.realValue(id,key)=>float v;
        if(v!=v) { 1=>failed; return 0.0; }
        return v;
    }
    fun void vector(string key, vec4 v) {
        put(key+".x",v.x); put(key+".y",v.y); put(key+".z",v.z); put(key+".w",v.w);
    }
    fun vec4 vector(string key) {
        return @(real(key+".x"),real(key+".y"),real(key+".z"),real(key+".w"));
    }
    fun string ref(string key) { return archive.target(id,key); }
    fun int link(string key, string target, string kind) {
        return archive.kind(target)==kind && archive.link(id,key,target);
    }
    fun int asset(string key, Object value) {
        if(value==null) return 0;
        value.typeOfInstance().name()=>string kind;
        for(0=>int i;i<objects.size();i++) if(objects[i]==value)
            return archive.mode(ids[i])!="NODE" && archive.link(id,key,ids[i]);
        id+"/"+key=>string target;
        0=>int ok;
        if(kind=="AudioBuffer") archive.snapshot(target,value $ AudioBuffer)=>ok;
        else if(kind=="VectorImage") archive.snapshot(target,value $ VectorImage)=>ok;
        else if(kind=="KeyframeCurve") archive.snapshot(target,value $ KeyframeCurve)=>ok;
        else if(kind=="KeyframeSequence") archive.snapshot(target,value $ KeyframeSequence)=>ok;
        else if(kind=="Model3D") archive.snapshotScene(target,value $ Model3D)=>ok;
        if(!ok) return 0;
        objects << value;
        ids << target;
        return archive.link(id,key,target);
    }
}

public class ProjectJSON extends TimelineJSON {
    fun int put(string id, AudioWaveProject project) {
        ProjectRecord r;
        if(project==null || project.rate<1 || project.rate>384000 || project.tracks.size()>256 ||
           !r.begin(this,id,"AudioWaveProject")) return 0;
        r.put("rate",project.rate);
        r.put("tracks",project.tracks.size());
        for(0=>int i;i<project.tracks.size();i++) {
            project.tracks[i] @=> AudioWaveTrack t;
            if(t==null || t.rate!=project.rate || t.channels<1 || t.channels>2 ||
               t.group<0 || t.group>2147483647 || t.clips.size()>4096) return 0;
            "track."+i+"."=>string k;
            r.put(k+"channels",t.channels);
            r.put(k+"group",t.group);
            r.put(k+"clips",t.clips.size());
            for(0=>int j;j<t.clips.size();j++) {
                t.at(j) @=> AudioWaveClip c;
                k+j+"."=>string p;
                if(c==null || c.audio.sampleRate()!=t.rate || c.audio.channels()!=t.channels ||
                   c.start<0 || c.start>1000000000-c.audio.frames() || !r.asset(p+"audio",c.audio)) return 0;
                r.put(p+"start",c.start);
                r.put(p+"label",c.label);
            }
        }
        return r.commit(this);
    }

    fun AudioWaveProject wave(string id, string root) {
        ProjectRecord r;
        AudioWaveProject result;
        if(!r.open(data,id,"AudioWaveProject") || !result.create(r.count("rate",384000))) return null;
        r.count("tracks",256)=>int tracks;
        for(0=>int i;i<tracks;i++) {
            "track."+i+"."=>string k;
            result.addTrack(r.count(k+"channels",2),r.count(k+"group",2147483647)) @=> AudioWaveTrack t;
            if(t==null) return null;
            r.count(k+"clips",4096)=>int clips;
            for(0=>int j;j<clips;j++) {
                k+j+"."=>string p;
                AudioWaveClip c;
                if(!data.restore(r.ref(p+"audio"),root,c.audio) || c.audio.sampleRate()!=t.rate ||
                   c.audio.channels()!=t.channels || !c.move(r.count(p+"start",1000000000))) return null;
                r.text(p+"label")=>c.label;
                t.clips << c;
            }
        }
        if(r.failed) return null;
        return result;
    }

    fun int validExport(AudioWaveFileExport e) {
        return e.sampleRate>=0 && e.sampleRate<=384000 &&
            (e.bits==0 || e.bits==16 || e.bits==24 || e.bits==32) &&
            (e.ditherSeed== -1 || (e.ditherSeed>=0 && e.ditherSeed<=2147483647*2+1 && (e.bits==16 || e.bits==24))) &&
            e.normalization>= -1 && e.normalization<=2 && e.targetDb>= -70 && e.targetDb<=0 &&
            e.ceilingDb>= -70 && e.ceilingDb<=0;
    }
    fun int put(string id, AudioWaveFileExport e) {
        ProjectRecord r;
        if(e==null || !validExport(e) || !r.begin(this,id,"AudioWaveFileExport")) return 0;
        r.put("sampleRate",e.sampleRate); r.put("bits",e.bits);
        r.put("ditherSeed",e.ditherSeed); r.put("normalization",e.normalization);
        r.put("targetDb",e.targetDb); r.put("ceilingDb",e.ceilingDb);
        return r.commit(this);
    }
    fun AudioWaveFileExport waveExport(string id) {
        ProjectRecord r;
        if(!r.open(data,id,"AudioWaveFileExport")) return null;
        AudioWaveFileExport e;
        r.count("sampleRate",384000)=>e.sampleRate;
        r.count("bits",32)=>e.bits;
        r.number("ditherSeed",-1,(2147483647*2+1))=>e.ditherSeed;
        r.number("normalization",-1,2)=>e.normalization;
        r.real("targetDb")=>e.targetDb;
        r.real("ceilingDb")=>e.ceilingDb;
        if(r.failed || !validExport(e)) return null;
        return e;
    }

    fun int put(string id, MediaAutomationLane lane) {
        ProjectRecord r;
        if(lane==null || !r.begin(this,id,"MediaAutomationLane")) return 0;
        r.put("origin",lane.origin); r.put("offset",lane.offset); r.put("rate",lane.rate);
        r.put("keys",lane.curve.count());
        if(lane.curve.count() && !r.asset("curve",lane.curve)) return 0;
        return r.commit(this);
    }
    fun MediaAutomationLane lane(string id,string root) {
        ProjectRecord r;
        if(!r.open(data,id,"MediaAutomationLane")) return null;
        MediaAutomationLane a;
        r.real("origin")=>a.origin; r.real("offset")=>a.offset; r.real("rate")=>a.rate;
        r.count("keys",100000)=>int n;
        if(r.failed || (n && !data.restore(r.ref("curve"),root,a.curve)) ||
           (!n && r.ref("curve")!="") || n!=a.curve.count()) return null;
        return a;
    }

    fun int put(string id, MediaMidiScale v) {
        ProjectRecord r;
        MediaMidiScale probe;
        if(v==null || !probe.configure(v.root,v.mask) ||
           !r.begin(this,id,"MediaMidiScale")) return 0;
        r.put("root",v.root);
        r.put("mask",v.mask);
        return r.commit(this);
    }
    fun MediaMidiScale scale(string id) {
        ProjectRecord r;
        MediaMidiScale v;
        if(!r.open(data,id,"MediaMidiScale") ||
           !v.configure(r.count("root",11),r.count("mask",4095)) || r.failed) return null;
        return v;
    }

    fun int put(string id, MediaMetronome v) {
        ProjectRecord r;
        MediaMetronome probe;
        if(v==null || !probe.configure(v.subdivisions,v.accent,v.beatGain,v.subdivisionGain) ||
           !r.begin(this,id,"MediaMetronome")) return 0;
        r.put("subdivisions",v.subdivisions);
        r.put("accent",v.accent);
        r.put("beatGain",v.beatGain);
        r.put("subdivisionGain",v.subdivisionGain);
        return r.commit(this);
    }
    fun MediaMetronome metronome(string id) {
        ProjectRecord r;
        MediaMetronome v;
        if(!r.open(data,id,"MediaMetronome") ||
           !v.configure(r.count("subdivisions",32),r.real("accent"),r.real("beatGain"),r.real("subdivisionGain")) || r.failed) return null;
        return v;
    }

    fun int put(string id, MediaTimeAnchor v) {
        ProjectRecord r;
        MediaTimeAnchor probe;
        if(v==null || !probe.set(v.coordinate,v.musical) ||
           !r.begin(this,id,"MediaTimeAnchor")) return 0;
        r.put("coordinate",v.coordinate);
        r.put("musical",v.musical);
        return r.commit(this);
    }
    fun MediaTimeAnchor anchor(string id) {
        ProjectRecord r;
        MediaTimeAnchor v;
        if(!r.open(data,id,"MediaTimeAnchor") ||
           !v.set(r.real("coordinate"),r.count("musical",1)) || r.failed) return null;
        return v;
    }

    fun int validMap(MediaMusicalTime map) {
        if(map.ppq<1 || map.ppq>32767 || !map.tempos.size() || !map.meters.size() ||
           map.tempos[0].x!=0 || map.tempos[0].y!=0 || map.meters[0].x!=0 || map.meters[0].y!=0) return 0;
        for(0=>int i;i<map.tempos.size();i++) {
            map.tempos[i]=>vec3 t;
            if(!(t.x>=0 && t.x<=268435455 && t.z>0 && t.z<=16.777215/map.ppq)) return 0;
            if(i) {
                map.tempos[i-1]=>vec3 prev;
                if(t.x<=prev.x || Math.fabs(t.y-(prev.y+(t.x-prev.x)*prev.z))>0.000001) return 0;
            }
        }
        for(0=>int i;i<map.meters.size();i++) {
            map.meters[i]=>vec4 m;
            if(!(m.x>=0 && m.x<=268435455 && m.z>=1 && m.z<=255 && m.w>=1 && m.w<=128) ||
               Math.floor(m.z)!=m.z || Math.floor(m.w)!=m.w || ((m.w$int)&((m.w$int)-1))) return 0;
            if(i) {
                map.meters[i-1]=>vec4 prev;
                if(m.x<=prev.x || m.y!=prev.y+Math.ceil((m.x-prev.x)/(4.0*map.ppq*prev.z/prev.w))) return 0;
            }
        }
        return 1;
    }
    fun int put(string id,MediaMusicalTime map) {
        ProjectRecord r;
        if(map==null || !validMap(map) || !r.begin(this,id,"MediaMusicalTime")) return 0;
        r.put("ppq",map.ppq);
        r.put("tempos",map.tempos.size()); r.put("meters",map.meters.size());
        for(0=>int i;i<map.tempos.size();i++) {
            map.tempos[i]=>vec3 t;
            r.put("tempo."+i+".tick",t.x);
            r.put("tempo."+i+".seconds",t.y);
            r.put("tempo."+i+".step",t.z);
        }
        for(0=>int i;i<map.meters.size();i++) r.vector("meter."+i,map.meters[i]);
        return r.commit(this);
    }
    fun MediaMusicalTime musicalTime(string id) {
        ProjectRecord r;
        if(!r.open(data,id,"MediaMusicalTime")) return null;
        MediaMusicalTime map;
        r.count("ppq",32767)=>map.ppq;
        r.count("tempos",21845)=>int tempos;
        r.count("meters",16384)=>int meters;
        for(0=>int i;i<tempos && !r.failed;i++) {
            "tempo."+i+"."=>string k;
            map.tempos << @(r.real(k+"tick"),r.real(k+"seconds"),r.real(k+"step"));
        }
        for(0=>int i;i<meters && !r.failed;i++) map.meters << r.vector("meter."+i);
        if(r.failed || !validMap(map)) return null;
        return map;
    }

    fun int put(string id,MediaTimecode tc) {
        ProjectRecord r;
        if(tc==null || !MediaTimecode.valid(tc.label,tc.rate) || tc.expected<0 || tc.expected>7 ||
           tc.direction< -1 || tc.direction>1 || (tc.expected && !tc.direction) ||
           !r.begin(this,id,"MediaTimecode")) return 0;
        r.vector("label",tc.label); r.put("rate",tc.rate);
        r.put("expected",tc.expected); r.put("direction",tc.direction);
        for(0=>int i;i<8;i++) {
            if(tc.nibbles[i]<0 || tc.nibbles[i]>15) return 0;
            r.put("nibble."+i,tc.nibbles[i]);
        }
        return r.commit(this);
    }
    fun MediaTimecode timecode(string id) {
        ProjectRecord r;
        if(!r.open(data,id,"MediaTimecode")) return null;
        MediaTimecode tc;
        r.vector("label")=>tc.label; r.count("rate",3)=>tc.rate;
        r.count("expected",7)=>tc.expected; r.number("direction",-1,1)=>tc.direction;
        for(0=>int i;i<8;i++) r.count("nibble."+i,15)=>tc.nibbles[i];
        if(r.failed || (tc.expected && !tc.direction) || !MediaTimecode.valid(tc.label,tc.rate)) return null;
        return tc;
    }

    fun int put(string id,MediaTimelineStems stems) {
        ProjectRecord r;
        if(stems==null || stems.busy || stems.names.size()!=stems.stems.size() ||
           stems.names.size()>8 || !r.begin(this,id,"MediaTimelineStems")) return 0;
        r.put("count",stems.names.size());
        for(0=>int i;i<stems.names.size();i++) {
            r.put("name."+i,stems.names[i]);
            if(!r.asset("stem."+i,stems.stems[i])) return 0;
        }
        return r.commit(this);
    }
    fun MediaTimelineStems stems(string id,string root) {
        ProjectRecord r;
        if(!r.open(data,id,"MediaTimelineStems")) return null;
        MediaTimelineStems result;
        r.count("count",8)=>int n;
        for(0=>int i;i<n;i++) {
            AudioBuffer audio;
            if(!data.restore(r.ref("stem."+i),root,audio)) return null;
            result.stems << audio;
            result.names << r.text("name."+i);
        }
        if(r.failed) return null;
        return result;
    }

    fun int put(string id,ModelClipLibrary library) {
        ProjectRecord r;
        if(library==null || library.names.size()!=library.sources.size() ||
           library.names.size()!=library.clips.size() || library.names.size()>256 ||
           !r.begin(this,id,"ModelClipLibrary")) return 0;
        r.put("count",library.names.size());
        for(0=>int i;i<library.names.size();i++) {
            if(library.sources[i]==null || library.clips[i]<0 ||
               library.clips[i]>=library.sources[i].animations() ||
               !r.asset("model."+i,library.sources[i])) return 0;
            r.put("name."+i,library.names[i]);
            r.put("clip."+i,library.clips[i]);
        }
        return r.commit(this);
    }
    fun ModelClipLibrary clipLibrary(string id,string root) {
        ProjectRecord r;
        if(!r.open(data,id,"ModelClipLibrary")) return null;
        ModelClipLibrary library;
        r.count("count",256)=>int n;
        for(0=>int i;i<n;i++) {
            Model3D model;
            r.ref("model."+i)=>string key;
            if(data.kind(key)=="ModelScene/1") {
                if(!data.restoreScene(key,root,model)) return null;
            } else if(!data.restore(key,root,model)) return null;
            if(!library.add(r.text("name."+i),model,r.count("clip."+i,2147483647))) return null;
        }
        if(r.failed) return null;
        return library;
    }
    fun int put(string id,ModelClipSchedule schedule) {
        ProjectRecord r;
        if(schedule==null || schedule.clips.size()!=schedule.repeats.size() ||
           schedule.timeline.count()!=schedule.clips.size() || !r.begin(this,id,"ModelClipSchedule") ||
           !r.asset("timeline",schedule.timeline)) return 0;
        for(0=>int i;i<schedule.clips.size();i++) {
            if(schedule.clips[i]<0 || schedule.repeats[i]<0 || schedule.repeats[i]>1) return 0;
            r.put("clip."+i,schedule.clips[i]); r.put("repeat."+i,schedule.repeats[i]);
        }
        return r.commit(this);
    }
    fun ModelClipSchedule clipSchedule(string id,string root) {
        ProjectRecord r;
        ModelClipSchedule s;
        if(!r.open(data,id,"ModelClipSchedule") || !data.restore(r.ref("timeline"),root,s.timeline)) return null;
        for(0=>int i;i<s.timeline.count() && !r.failed;i++) {
            s.clips << r.count("clip."+i,2147483647);
            s.repeats << r.count("repeat."+i,1);
        }
        if(r.failed) return null;
        return s;
    }

    fun int put(string id,VideoCaptionCue cue) {
        ProjectRecord r;
        VideoCaptionCue probe;
        if(cue==null || !probe.configure(cue.startMs,cue.endMs,cue.graphic,cue.x,cue.y,cue.width,cue.height) ||
           !r.begin(this,id,"VideoCaptionCue") || !r.asset("graphic",cue.graphic)) return 0;
        r.put("startMs",cue.startMs); r.put("endMs",cue.endMs);
        r.put("x",cue.x); r.put("y",cue.y); r.put("width",cue.width); r.put("height",cue.height);
        return r.commit(this);
    }
    fun VideoCaptionCue caption(string id,string root) {
        ProjectRecord r;
        VideoCaptionCue cue;
        VectorImage graphic;
        if(!r.open(data,id,"VideoCaptionCue") || !data.restore(r.ref("graphic"),root,graphic) ||
           !cue.configure(r.count("startMs",2147483647),r.count("endMs",2147483647),graphic,
                r.number("x",(-2147483647-1),2147483647),r.number("y",(-2147483647-1),2147483647),
                r.count("width",4096),r.count("height",4096)) || r.failed) return null;
        return cue;
    }

    fun int put(string id,TextFolioPalette v) {
        ProjectRecord r;
        if(v==null || v.colors.size()!=v.names.size() ||
           !r.begin(this,id,"TextFolioPalette")) return 0;
        r.put("count",v.names.size());
        for(0=>int i;i<v.names.size();i++) {
            r.put("name."+i,v.names[i]);
            r.put("color."+i,v.colors[i]);
        }
        return r.commit(this);
    }
    fun TextFolioPalette palette(string id) {
        ProjectRecord r;
        if(!r.open(data,id,"TextFolioPalette")) return null;
        TextFolioPalette v;
        r.count("count",256)=>int n;
        for(0=>int i;i<n;i++)
            if(!v.set(r.text("name."+i),r.number("color."+i,0,16777215)) ||
               v.names.size()!=i+1) return null;
        if(r.failed) return null;
        return v;
    }

    fun int put(string id,TextFolioIndex v) {
        ProjectRecord r;
        if(v==null || v.pages.size()!=v.labels.size() || v.levels.size()!=v.labels.size() ||
           !r.begin(this,id,"TextFolioIndex")) return 0;
        r.put("count",v.labels.size());
        for(0=>int i;i<v.labels.size();i++) {
            r.put("label."+i,v.labels[i]);
            r.put("page."+i,v.pages[i]);
            r.put("level."+i,v.levels[i]);
        }
        return r.commit(this);
    }
    fun TextFolioIndex folioIndex(string id) {
        ProjectRecord r;
        if(!r.open(data,id,"TextFolioIndex")) return null;
        TextFolioIndex v;
        r.count("count",512)=>int n;
        for(0=>int i;i<n;i++)
            if(!v.mark(r.text("label."+i),r.number("page."+i,0,127),r.number("level."+i,-1,8)) ||
               v.labels.size()!=i+1) return null;
        if(r.failed) return null;
        return v;
    }

    fun int put(string id,TextFolioNotes v) {
        ProjectRecord r;
        if(v==null || v.bodies.size()!=v.keys.size() || v.pages.size()!=v.keys.size() ||
           !r.begin(this,id,"TextFolioNotes")) return 0;
        r.put("count",v.keys.size());
        for(0=>int i;i<v.keys.size();i++) {
            r.put("key."+i,v.keys[i]);
            r.put("body."+i,v.bodies[i]);
            r.put("page."+i,v.pages[i]);
        }
        return r.commit(this);
    }
    fun TextFolioNotes notes(string id) {
        ProjectRecord r;
        if(!r.open(data,id,"TextFolioNotes")) return null;
        TextFolioNotes v;
        r.count("count",256)=>int n;
        for(0=>int i;i<n;i++)
            if(!v.set(r.text("key."+i),r.text("body."+i),r.number("page."+i,-1,127)) ||
               v.keys.size()!=i+1) return null;
        if(r.failed) return null;
        return v;
    }

    // A group and a recalled scene must refer to the caller's live mixer.
    fun int matchesMixer(string id,MediaTimelineMixer m) {
        ProjectRecord r;
        if(m==null || !r.open(data,id,"MediaTimelineMixer") ||
           r.count("strips",256)!=m.strips.size() || r.count("routes",4096)!=m.routes.size()) return 0;
        for(0=>int i;i<m.strips.size();i++)
            if(m.at(i)==null || m.at(i).role!=r.count("strip."+i+".role",4)) return 0;
        for(0=>int i;i<m.routes.size();i++) {
            m.routes[i] @=> MediaMixerRoute route;
            "route."+i+"."=>string k;
            if(route==null || route.from!=r.count(k+"from",255) || route.to!=r.count(k+"to",255) ||
               route.sourceChannel!=r.count(k+"source",1) || route.targetChannel!=r.count(k+"target",1) ||
               route.stage!=r.count(k+"stage",1)) return 0;
        }
        return !r.failed;
    }
    fun int putGroup(string id,MediaMixerGroup group,string mixerID,MediaTimelineMixer m) {
        ProjectRecord r;
        if(group==null || !matchesMixer(mixerID,m) || !r.begin(this,id,"MediaMixerGroup") ||
           !r.link("mixer",mixerID,"MediaTimelineMixer/1")) return 0;
        r.put("count",group.members.size());
        for(0=>int i;i<group.members.size();i++) {
            -1=>int index;
            for(0=>int j;j<m.strips.size();j++) if(m.at(j)==group.members[i]) j=>index;
            if(index<0) return 0;
            r.put("strip."+i,index);
        }
        return r.commit(this);
    }
    fun MediaMixerGroup group(string id,MediaTimelineMixer m) {
        ProjectRecord r;
        if(!r.open(data,id,"MediaMixerGroup") || !matchesMixer(r.ref("mixer"),m)) return null;
        MediaMixerGroup g;
        r.count("count",256)=>int n;
        for(0=>int i;i<n;i++) if(!g.add(m.at(r.count("strip."+i,255)))) return null;
        if(r.failed) return null;
        return g;
    }

    fun int putScene(string id,MediaMixerScene scene,string mixerID) {
        ProjectRecord r;
        if(scene==null || !matchesMixer(mixerID,scene.mixer) ||
           scene.strips.size()!=scene.mixer.strips.size() || scene.routes.size()!=scene.mixer.routes.size() ||
           scene.stripFlags.size()!=scene.strips.size() || scene.stripLevels.size()!=scene.strips.size() ||
           scene.sends.size()!=scene.routes.size() || !r.begin(this,id,"MediaMixerScene") ||
           !r.link("mixer",mixerID,"MediaTimelineMixer/1")) return 0;
        for(0=>int i;i<scene.strips.size();i++) {
            if(scene.strips[i]!=scene.mixer.at(i)) return 0;
            r.vector("levels."+i,scene.stripLevels[i]);
            r.vector("flags."+i,scene.stripFlags[i]);
        }
        for(0=>int i;i<scene.routes.size();i++) {
            if(scene.routes[i]!=scene.mixer.routes[i]) return 0;
            r.put("send."+i,scene.sends[i]);
        }
        return r.commit(this);
    }
    fun MediaMixerScene scene(string id,MediaTimelineMixer m) {
        ProjectRecord r;
        MediaMixerScene result;
        if(!r.open(data,id,"MediaMixerScene") || !matchesMixer(r.ref("mixer"),m) ||
           !result.capture(m)) return null;
        for(0=>int i;i<result.strips.size();i++) {
            r.vector("levels."+i)=>vec4 v;
            r.vector("flags."+i)=>vec4 f;
            if(v.x<0 || v.x>16 || v.y<0 || v.y>16 || v.z< -1 || v.z>1 || v.w<0 || v.w>2 ||
               (f.x!=0 && f.x!=1) || (f.y!=0 && f.y!=1) ||
               (f.z!=0 && f.z!=1) || (f.w!=0 && f.w!=1)) return null;
            v=>result.stripLevels[i]; f=>result.stripFlags[i];
        }
        for(0=>int i;i<result.sends.size();i++) {
            r.real("send."+i)=>float gain;
            if(gain<0 || gain>16) return null;
            gain=>result.sends[i];
        }
        if(r.failed) return null;
        return result;
    }

    // Long-lived file references need a caller-owned extraction path.
    fun int putImage(string id, TextFolioImage image, string assetID) {
        ProjectRecord r;
        if(image==null || image.path()=="" || !r.begin(this,id,"TextFolioImage")) return 0;
        if(assetID=="") {
            id+"/image"=>assetID;
            if(!r.archive.embedFile(assetID,"RasterImage",image.path())) return 0;
        }
        if(!r.link("image",assetID,"RasterImage")) return 0;
        return r.commit(this);
    }
    fun TextFolioImage image(string id,string root,string destination) {
        ProjectRecord r;
        if(!r.open(data,id,"TextFolioImage")) return null;
        r.ref("image")=>string key;
        if(data.kind(key)!="RasterImage") return null;
        TextFolioImage result;
        if(data.mode(key)=="REFERENCE") {
            if(!result.link(data.resolve(key,root))) return null;
        } else if(!result.link(destination) || !data.extract(key,destination)) return null;
        return result;
    }
    fun int matchesSession(string id,MediaTimelineSession sound) {
        ProjectRecord r;
        if(sound==null || !r.open(data,id,"MediaTimelineSession") ||
           r.count("rate",384000)!=sound.rate || r.count("channels",8)!=sound.outputChannels ||
           r.count("division",32767)!=sound.division || r.count("tracks",256)!=sound.tracks.size() ||
           r.count("audio",256)!=sound.audio.size() || r.count("midi",256)!=sound.sequences.size()) return 0;
        return !r.failed;
    }

    fun int putVideoLink(string id,MediaTimelineVideo v,string sessionID,string assetID) {
        ProjectRecord r;
        if(v==null || !matchesSession(sessionID,v.session) || v.videoPath=="" || !(v.fps>0) ||
           !r.begin(this,id,"MediaTimelineVideo") || !r.link("session",sessionID,"MediaTimelineSession/1")) return 0;
        if(assetID=="") {
            id+"/clip"=>assetID;
            if(!r.archive.embedFile(assetID,"VideoClip",v.videoPath)) return 0;
        }
        if(!r.link("clip",assetID,"VideoClip")) return 0;
        r.put("offset",v.offset); r.put("fps",v.fps);
        return r.commit(this);
    }
    fun MediaTimelineVideo videoLink(string id,string root,string destination) {
        if(data.kind(id)!="MediaTimelineVideo/1") return null;
        return videoLink(id,root,destination,session(data.target(id,"session"),root));
    }
    fun MediaTimelineVideo videoLink(string id,string root,string destination,MediaTimelineSession sound) {
        ProjectRecord r;
        if(!r.open(data,id,"MediaTimelineVideo") || !matchesSession(r.ref("session"),sound)) return null;
        r.ref("clip")=>string key;
        r.number("offset",-1000000000,1000000000)=>int offset;
        r.real("fps")=>float fps;
        if(sound==null || r.failed || fps<=0 || data.kind(key)!="VideoClip") return null;
        if(data.mode(key)=="REFERENCE") data.resolve(key,root)=>destination;
        else if(!data.extract(key,destination)) return null;
        MediaTimelineVideo result;
        if(!result.bind(sound,destination,offset) || result.fps!=fps) return null;
        return result;
    }

    // Only application-provided instances are eligible for runtime links.
    // The archive cannot load code or open a device by name.
    string runtimeNames[0];
    Object @ runtimeValues[0];

    fun int bindRuntime(string name,Object instance) {
        if(instance==null || name==null || !name.length() || name.length()>256) return 0;
        for(0=>int i;i<runtimeNames.size();i++)
            if(runtimeNames[i]==name || runtimeValues[i]==instance) return 0;
        runtimeNames << name;
        runtimeValues << instance;
        return 1;
    }
    fun void clearRuntime() { runtimeNames.clear(); runtimeValues.clear(); }
    fun string runtimeName(Object instance) {
        for(0=>int i;i<runtimeValues.size();i++) if(runtimeValues[i]==instance) return runtimeNames[i];
        return "";
    }
    fun Object runtimeValue(string name,string kind) {
        for(0=>int i;i<runtimeNames.size();i++)
            if(runtimeNames[i]==name && runtimeValues[i].typeOfInstance().isa(kind)) return runtimeValues[i];
        return null;
    }

    fun int put(string id,AudioWaveChain chain) {
        ProjectRecord r;
        if(chain==null || chain.effects.size()!=chain.bypassed.size() ||
           !r.begin(this,id,"AudioWaveChain")) return 0;
        r.put("count",chain.effects.size());
        for(0=>int i;i<chain.effects.size();i++) {
            runtimeName(chain.effects[i])=>string name;
            if(name=="") return 0;
            r.put("effect."+i,name); r.put("bypass."+i,chain.bypassed[i]);
        }
        return r.commit(this);
    }
    fun AudioWaveChain audioChain(string id) {
        ProjectRecord r;
        if(!r.open(data,id,"AudioWaveChain")) return null;
        AudioWaveChain chain;
        r.count("count",256)=>int n;
        for(0=>int i;i<n;i++) {
            runtimeValue(r.text("effect."+i),"AudioWaveEffect") $ AudioWaveEffect @=> AudioWaveEffect effect;
            if(chain.add(effect)!=i || !chain.bypass(i,r.count("bypass."+i,1))) return null;
        }
        if(r.failed) return null;
        return chain;
    }
    fun int put(string id,VideoFrameChain chain) {
        ProjectRecord r;
        if(chain==null || chain.effects.size()!=chain.enabled.size() ||
           !r.begin(this,id,"VideoFrameChain")) return 0;
        r.put("count",chain.effects.size()); r.put("bypass",chain.bypassed);
        for(0=>int i;i<chain.effects.size();i++) {
            runtimeName(chain.effects[i])=>string name;
            if(name=="") return 0;
            r.put("effect."+i,name); r.put("enabled."+i,chain.enabled[i]);
        }
        return r.commit(this);
    }
    fun VideoFrameChain videoChain(string id) {
        ProjectRecord r;
        if(!r.open(data,id,"VideoFrameChain")) return null;
        VideoFrameChain chain;
        r.count("count",256)=>int n;
        for(0=>int i;i<n;i++) {
            runtimeValue(r.text("effect."+i),"VideoFrameEffect") $ VideoFrameEffect @=> VideoFrameEffect effect;
            if(chain.add(effect)!=i || !chain.enable(i,r.count("enabled."+i,1))) return null;
        }
        if(!chain.bypass(r.count("bypass",1)) || r.failed) return null;
        return chain;
    }
    fun int put(string id,MediaMidiPatch patch) {
        ProjectRecord r;
        if(patch==null || patch.sources.size()!=patch.endpoints.size() ||
           !r.begin(this,id,"MediaMidiPatch")) return 0;
        r.put("count",patch.sources.size());
        for(0=>int i;i<patch.sources.size();i++) {
            runtimeName(patch.endpoints[i])=>string name;
            if(name=="") return 0;
            r.put("endpoint."+i,name); r.put("source."+i,patch.sources[i]);
        }
        return r.commit(this);
    }
    fun MediaMidiPatch midiPatch(string id) {
        ProjectRecord r;
        if(!r.open(data,id,"MediaMidiPatch")) return null;
        MediaMidiPatch patch;
        r.count("count",4096)=>int n;
        for(0=>int i;i<n;i++) {
            runtimeValue(r.text("endpoint."+i),"MediaMidiEndpoint") $ MediaMidiEndpoint @=> MediaMidiEndpoint port;
            if(patch.connect(r.count("source."+i,65535),port)!=i) return null;
        }
        if(r.failed) return null;
        return patch;
    }
    fun int putCue(string id,MediaClipCue cue,string sessionID) {
        ProjectRecord r;
        if(cue==null || cue.active || !cue.available() || !matchesSession(sessionID,cue.session) ||
           !r.begin(this,id,"MediaClipCue") ||
           !r.link("session",sessionID,"MediaTimelineSession/1")) return 0;
        r.put("track",cue.trackIndex); r.put("source",cue.source);
        r.put("offset",cue.offset); r.put("length",cue.length); r.put("ticks",cue.ticks);
        return r.commit(this);
    }
    fun MediaClipCue clipCue(string id,string root) {
        if(data.kind(id)!="MediaClipCue/1") return null;
        return clipCue(id,session(data.target(id,"session"),root));
    }
    fun MediaClipCue clipCue(string id,MediaTimelineSession sound) {
        ProjectRecord r;
        if(!r.open(data,id,"MediaClipCue") || !matchesSession(r.ref("session"),sound)) return null;
        MediaClipCue cue;
        if(!cue.bind(sound,r.count("track",255),r.count("source",255),
           r.count("offset",1000000000),r.count("length",1000000000),r.count("ticks",268435455)) ||
           r.failed) return null;
        return cue;
    }

    // Preserve conversion diagnostics instead of claiming lossless interchange.
    fun int putScore(string id,MusicScore score,string metadata[],string diagnostics[]) {
        MusicXMLDocument doc;
        return MusicScoreXml.write(score,doc,1,metadata,diagnostics) && data.snapshot(id,doc);
    }
    fun MusicScore score(string id,string root,string metadata[],string diagnostics[]) {
        MusicXMLDocument doc;
        if(!data.restore(id,root,doc)) return null;
        return MusicScoreXml.read(doc,metadata,diagnostics);
    }
}
