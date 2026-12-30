@import "./MediaArchive.ck";
@import "../video/VideoTimeline.ck";
@import "../midi/MediaTimelineMixer.ck";

// All media links point to ordinary MediaArchive resources. A new writer
// stages each operation so a failed export cannot leave half a sequence.
class TimelineWriter {
    MediaArchive data;
    Object @ objects[0];
    string ids[0];

    fun int number(string id, string key, int value) {
        return data.setProperty(id,key,Std.itoa(value));
    }

    fun int asset(string id, string key, Object value) {
        if(value==null) return 0;
        for(0=>int i;i<objects.size();i++) if(objects[i]==value)
            return data.link(id,key,ids[i]);
        id+"/"+key => string ref;
        value.typeOfInstance().name() => string kind;
        0 => int ok;
        if(kind=="AudioBuffer") data.snapshot(ref,value $ AudioBuffer)=>ok;
        else if(kind=="MidiSequence") data.snapshot(ref,value $ MidiSequence)=>ok;
        else if(kind=="RasterImage") data.snapshot(ref,value $ RasterImage)=>ok;
        else if(kind=="VectorImage") data.snapshot(ref,value $ VectorImage)=>ok;
        else if(kind=="KeyframeCurve") data.snapshot(ref,value $ KeyframeCurve)=>ok;
        if(!ok) return 0;
        objects << value;
        ids << ref;
        return data.link(id,key,ref);
    }

    fun int curve(string id, string key, KeyframeCurve value) {
        if(!number(id,key,value.count())) return 0;
        return !value.count() || asset(id,key,value);
    }

    fun int playlist(string id, string prefix, MediaTimelinePlaylist list) {
        if(list==null || !number(id,prefix+"count",list.regions.size())) return 0;
        for(0=>int i;i<list.regions.size();i++) {
            prefix+i+"." => string k;
            list.at(i) @=> MediaTimelineRegion r;
            if(r==null || !number(id,k+"source",r.source) || !number(id,k+"offset",r.offset)
               || !number(id,k+"start",r.start) || !number(id,k+"length",r.length)
               || !number(id,k+"group",r.group) || !number(id,k+"priority",r.priority)
               || !number(id,k+"fadeIn",r.fadeIn) || !number(id,k+"fadeOut",r.fadeOut)
               || !data.setReal(id,k+"gain",r.gain) || !data.setReal(id,k+"opacity",r.opacity)
               || !curve(id,k+"envelope",r.envelope)) return 0;
        }
        return 1;
    }

    fun int session(string id, MediaTimelineSession s) {
        MediaTimelineSession probe;
        if(s==null || !probe.create(s.rate,s.outputChannels,s.division,s.tempo) ||
           s.audio.size()>256 || s.sequences.size()>256 || s.tracks.size()>256 ||
           !data.node(id,"MediaTimelineSession/1") || !number(id,"rate",s.rate)
           || !number(id,"channels",s.outputChannels) || !number(id,"division",s.division)
           || !data.setReal(id,"tempo",s.tempo) || !number(id,"audio",s.audio.size())
           || !number(id,"midi",s.sequences.size()) || !number(id,"tracks",s.tracks.size())) return 0;
        for(0=>int i;i<s.audio.size();i++) if(!asset(id,"audio."+i,s.audio[i])) return 0;
        for(0=>int i;i<s.sequences.size();i++) if(!asset(id,"midi."+i,s.sequences[i])) return 0;
        for(0=>int i;i<s.tracks.size();i++) {
            s.tracks[i] @=> MediaTimelineTrack t;
            "track."+i+"." => string k;
            if(t==null || t.selected()==null || !number(id,k+"channels",t.channels)
               || !number(id,k+"midi",t.midi) || !number(id,k+"active",t.active)
               || !number(id,k+"lists",t.playlists.size())) return 0;
            for(0=>int j;j<t.playlists.size();j++)
                if(!playlist(id,k+j+".",t.playlists[j])) return 0;
        }
        return 1;
    }

    fun int video(string id, VideoTimeline v, int depth) {
        VideoTimeline probe;
        if(v==null || depth>=16 || !probe.create(v.width,v.height,v.fpsNumerator,v.fpsDenominator,
                                                v.pixelX,v.pixelY,v.scan) ||
           v.sources.size()>256 || v.tracks.size()>64 || v.parents.size()>256 || v.marks.size()>4096 ||
           v.sources.size()!=v.folders.size()
           || v.tracks.size()!=v.visible.size() || v.parents.size()!=v.folderNames.size()
           || v.audioMute.size()!=v.audioSolo.size() || v.audioMute.size()>v.sound.tracks.size()
           || !data.node(id,"VideoTimeline/1") || !number(id,"width",v.width)
           || !number(id,"height",v.height) || !number(id,"fpsN",v.fpsNumerator)
           || !number(id,"fpsD",v.fpsDenominator) || !number(id,"pixelX",v.pixelX)
           || !number(id,"pixelY",v.pixelY) || !number(id,"scan",v.scan)
           || !number(id,"folders",v.parents.size()) || !number(id,"sources",v.sources.size())
           || !number(id,"tracks",v.tracks.size()) || !number(id,"marks",v.marks.size())
           || !session(id+"/sound",v.sound) || !data.link(id,"sound",id+"/sound")
           || !number(id,"audioStates",v.audioMute.size())) return 0;
        for(0=>int i;i<v.audioMute.size();i++)
            if(!number(id,"mute."+i,v.audioMute[i]) || !number(id,"solo."+i,v.audioSolo[i])) return 0;
        for(0=>int i;i<v.parents.size();i++)
            if(!number(id,"parent."+i,v.parents[i]) || !data.setProperty(id,"folder."+i,v.folderNames[i])) return 0;
        for(0=>int i;i<v.sources.size();i++) {
            v.sources[i] @=> VideoTimelineSource s;
            "source."+i+"." => string k;
            if(s==null || s.length<1 || s.length>1000000000 || s.frames.size()>256 ||
               s.proxies.size()>256 || (s.nested!=null && s.proxies.size()) ||
               (s.frames.size()>0)+(s.generator!=null)+(s.nested!=null)!=1 ||
               !number(id,k+"folder",v.folders[i]) || !number(id,k+"length",s.length)
               || !number(id,k+"frames",s.frames.size()) || !number(id,k+"proxies",s.proxies.size())
               || !number(id,k+"vector",s.generator!=null) || !number(id,k+"nested",s.nested!=null)) return 0;
            for(0=>int j;j<s.frames.size();j++) if(!asset(id,k+"frame."+j,s.frames[j])) return 0;
            for(0=>int j;j<s.proxies.size();j++) if(!asset(id,k+"proxy."+j,s.proxies[j])) return 0;
            if(s.generator!=null && !asset(id,k+"generator",s.generator)) return 0;
            if(s.nested!=null) {
                if(!s.nested.typeOfInstance().isa("VideoTimeline")) return 0;
                "" => string child;
                for(0=>int j;j<objects.size();j++) if(objects[j]==s.nested) ids[j]=>child;
                if(child=="") {
                    id+"/v"+i=>child;
                    if(!video(child,s.nested $ VideoTimeline,depth+1)) return 0;
                    objects << s.nested;
                    ids << child;
                }
                if(!data.link(id,k+"child",child)) return 0;
            }
        }
        for(0=>int i;i<v.tracks.size();i++)
            if(!number(id,"visible."+i,v.visible[i]) || !playlist(id,"track."+i+".",v.tracks[i])) return 0;
        for(0=>int i;i<v.marks.size();i++) {
            v.marks[i] @=> VideoTimelineMarker m;
            if(m==null || !number(id,"first."+i,m.first) || !number(id,"end."+i,m.end)
               || !number(id,"category."+i,m.category)) return 0;
        }
        return 1;
    }

    fun int mixer(string id, MediaTimelineMixer mix) {
        if(mix==null || !data.node(id,"MediaTimelineMixer/1")
           || !number(id,"strips",mix.strips.size()) || !number(id,"routes",mix.routes.size())) return 0;
        for(0=>int i;i<mix.strips.size();i++) {
            mix.at(i) @=> MediaMixerStrip s;
            "strip."+i+"." => string k;
            // Do not silently drop live UGen insertions.
            if(s==null || s.insertion[0]!=null || s.insertion[1]!=null || !number(id,k+"role",s.role)
               || !number(id,k+"mono",s.mono) || !number(id,k+"mute",s.muted)
               || !number(id,k+"solo",s.solo) || !number(id,k+"armed",s.armed)
               || !data.setReal(id,k+"gain",s.gain) || !data.setReal(id,k+"vca",s.vca)
               || !data.setReal(id,k+"width",s.width) || !data.setReal(id,k+"pan",s.position)
               || !curve(id,k+"automation",s.automation)) return 0;
        }
        for(0=>int i;i<mix.routes.size();i++) {
            mix.routes[i] @=> MediaMixerRoute r;
            "route."+i+"." => string k;
            if(r==null || !number(id,k+"from",r.from) || !number(id,k+"to",r.to)
               || !number(id,k+"source",r.sourceChannel) || !number(id,k+"target",r.targetChannel)
               || !number(id,k+"stage",r.stage) || !data.setReal(id,k+"gain",r.send.gain())) return 0;
        }
        return 1;
    }
}

class TimelineReader {
    MediaArchive @ data;
    string root;
    int failed;
    VideoTimeline @ children[0];
    string names[0];

    // One instance per resource ID during a single graph restoration.
    Object @ assets[0];
    string assetIDs[0];

    fun Object asset(string id, string kind) {
        if(id=="" || data.kind(id)!=kind) return null;
        for(0=>int i;i<assetIDs.size();i++) if(assetIDs[i]==id) return assets[i];
        Object @ result;
        if(kind=="AudioBuffer") {
            AudioBuffer value;
            if(!data.restore(id,root,value)) return null;
            value @=> result;
        }
        if(kind=="MidiSequence") {
            MidiSequence value;
            if(!data.restore(id,root,value)) return null;
            value @=> result;
        }
        if(kind=="RasterImage") {
            RasterImage value;
            if(!data.restore(id,root,value)) return null;
            value @=> result;
        }
        if(kind=="VectorImage") {
            VectorImage value;
            if(!data.restore(id,root,value)) return null;
            value @=> result;
        }
        if(result==null) return null;
        assetIDs << id;
        assets << result;
        return result;
    }

    fun int number(string id, string key, int low, int high) {
        data.property(id,key) => string text;
        if(text.length()>12) { 1=>failed; return low; }
        Std.atoi(text) => int value;
        if(Std.itoa(value)!=text || value<low || value>high) { 1=>failed; return low; }
        return value;
    }
    fun int count(string id, string key, int maximum) {
        return number(id,key,0,maximum);
    }
    fun float real(string id, string key, float low, float high) {
        data.realValue(id,key) => float value;
        if(!(value>=low && value<=high)) { 1=>failed; return low; }
        return value;
    }
    fun int curve(string id, string key, KeyframeCurve value) {
        count(id,key,1000000000) => int n;
        data.target(id,key) => string ref;
        if(!n) return !failed && ref=="";
        return data.restore(ref,root,value) && value.count()==n;
    }
    fun int playlist(string id, string prefix, MediaTimelineSession s, VideoTimeline v, int track) {
        count(id,prefix+"count",4096) => int n;
        for(0=>int i;i<n;i++) {
            prefix+i+"." => string k;
            count(id,k+"source",255) => int resource;
            count(id,k+"offset",1000000000) => int offset;
            count(id,k+"start",1000000000) => int start;
            count(id,k+"length",1000000000) => int length;
            MediaTimelineRegion @ r;
            if(v!=null) {
                if(v.place(track,resource,offset,start,length)!=i) return 0;
                v.tracks[track].at(i) @=> r;
            } else {
                if(s.addRegion(track,resource,offset,start,length)!=i) return 0;
                s.tracks[track].selected().at(i) @=> r;
            }
            count(id,k+"group",2147483647)=>r.group;
            number(id,k+"priority",-1000000,1000000)=>r.priority;
            count(id,k+"fadeIn",1000000000)=>r.fadeIn;
            count(id,k+"fadeOut",1000000000)=>r.fadeOut;
            real(id,k+"gain",0,16)=>r.gain;
            real(id,k+"opacity",0,1)=>r.opacity;
            if(failed || !curve(id,k+"envelope",r.envelope)) return 0;
        }
        return !failed;
    }

    fun MediaTimelineSession session(string id) {
        MediaTimelineSession s;
        if(data.mode(id)!="NODE" || data.kind(id)!="MediaTimelineSession/1" ||
           !s.create(count(id,"rate",384000),count(id,"channels",8),count(id,"division",32767),
                     real(id,"tempo",4,1000))) return null;
        count(id,"audio",256)=>int audioCount;
        count(id,"midi",256)=>int midiCount;
        count(id,"tracks",256)=>int tracks;
        if(failed) return null;
        for(0=>int i;i<audioCount;i++) {
            asset(data.target(id,"audio."+i),"AudioBuffer") $ AudioBuffer @=> AudioBuffer audio;
            if(audio==null || audio.sampleRate()!=s.rate) return null;
            s.audio << audio;
        }
        for(0=>int i;i<midiCount;i++) {
            asset(data.target(id,"midi."+i),"MidiSequence") $ MidiSequence @=> MidiSequence midi;
            if(midi==null || midi.ticksPerQuarter()!=s.division) return null;
            s.sequences << midi;
        }
        for(0=>int i;i<tracks;i++) {
            "track."+i+"." => string k;
            if(s.addTrack(count(id,k+"channels",8),count(id,k+"midi",1))!=i) return null;
            s.tracks[i] @=> MediaTimelineTrack t;
            number(id,k+"lists",1,256)=>int n;
            for(0=>int j;j<n;j++) {
                if(j) t.playlists << new MediaTimelinePlaylist;
                if(!t.select(j) || !playlist(id,k+j+".",s,null,i)) return null;
            }
            if(!t.select(count(id,k+"active",n-1)) || failed) return null;
        }
        return s;
    }

    fun VideoTimeline video(string id, int depth) {
        if(depth>=16 || data.mode(id)!="NODE" || data.kind(id)!="VideoTimeline/1") return null;
        for(0=>int i;i<names.size();i++) if(names[i]==id) return children[i];
        // An unfinished entry is a cycle, not a second copy of this sequence.
        names.size()=>int slot;
        names << id;
        children << null;
        VideoTimeline v;
        if(!v.create(count(id,"width",4096),count(id,"height",4096),count(id,"fpsN",120000),
                     count(id,"fpsD",1001),count(id,"pixelX",10000),count(id,"pixelY",10000),
                     count(id,"scan",2))) return null;
        session(data.target(id,"sound")) @=> MediaTimelineSession sound;
        if(sound==null) return null;
        sound @=> v.sound;
        count(id,"audioStates",sound.tracks.size())=>int states;
        for(0=>int i;i<states;i++) {
            v.audioMute << count(id,"mute."+i,1);
            v.audioSolo << count(id,"solo."+i,1);
        }
        count(id,"folders",256)=>int folders;
        for(0=>int i;i<folders;i++)
            if(v.folder(data.property(id,"folder."+i),number(id,"parent."+i,-1,i-1))!=i) return null;
        count(id,"sources",256)=>int sources;
        for(0=>int i;i<sources;i++) {
            "source."+i+"." => string k;
            VideoTimelineSource s;
            number(id,k+"length",1,1000000000)=>s.length;
            count(id,k+"frames",256)=>int frames;
            count(id,k+"proxies",256)=>int proxies;
            count(id,k+"vector",1)=>int vector;
            count(id,k+"nested",1)=>int nested;
            if(failed || (frames>0)+vector+nested!=1 || (nested && proxies)) return null;
            for(0=>int j;j<frames+proxies;j++) {
                (j<frames ? "frame."+j : "proxy."+(j-frames))=>string role;
                asset(data.target(id,k+role),"RasterImage") $ RasterImage @=> RasterImage image;
                if(image==null) return null;
                if(j<frames) s.frames << image;
                else s.proxies << image;
            }
            if(vector) {
                asset(data.target(id,k+"generator"),"VectorImage") $ VectorImage @=> s.generator;
                if(s.generator==null) return null;
            }
            if(nested) {
                video(data.target(id,k+"child"),depth+1) @=> VideoTimeline child;
                if(child==null || v.nest(child)!=i) return null;
                s.length=>v.sources[i].length;
            } else if(v.addSource(s)!=i) return null;
            if(!v.setFolder(i,number(id,k+"folder",-1,folders-1))) return null;
        }
        count(id,"tracks",64)=>int tracks;
        for(0=>int i;i<tracks;i++)
            if(v.addTrack()!=i || !v.showTrack(i,count(id,"visible."+i,1))
               || !playlist(id,"track."+i+".",null,v,i)) return null;
        count(id,"marks",4096)=>int marks;
        for(0=>int i;i<marks;i++)
            if(v.addMarker(count(id,"first."+i,1000000000),count(id,"end."+i,1000000000),
                           count(id,"category."+i,2147483647))!=i) return null;
        if(failed) return null;
        v @=> children[slot];
        return v;
    }

    fun MediaTimelineMixer mixer(string id) {
        if(data.mode(id)!="NODE" || data.kind(id)!="MediaTimelineMixer/1") return null;
        MediaTimelineMixer mix;
        count(id,"strips",256)=>int strips;
        for(0=>int i;i<strips;i++) {
            "strip."+i+"."=>string k;
            if(mix.add(count(id,k+"role",4))!=i) return null;
            mix.at(i) @=> MediaMixerStrip s;
            count(id,k+"mute",1)=>s.muted;
            count(id,k+"solo",1)=>s.solo;
            count(id,k+"armed",1)=>s.armed;
            real(id,k+"gain",0,16)=>s.gain;
            real(id,k+"vca",0,16)=>s.vca;
            if(!s.spatial(count(id,k+"mono",1),real(id,k+"pan",-1,1),real(id,k+"width",0,2))
               || !curve(id,k+"automation",s.automation)) return null;
        }
        count(id,"routes",4096)=>int routes;
        for(0=>int i;i<routes;i++) {
            "route."+i+"."=>string k;
            if(mix.connect(count(id,k+"from",255),count(id,k+"source",1),count(id,k+"to",255),
               count(id,k+"target",1),count(id,k+"stage",1),real(id,k+"gain",0,16))!=i) return null;
        }
        if(failed) return null;
        mix.refresh();
        return mix;
    }
}

public class TimelineJSON {
    MediaArchive data;
    Object @ bindings[0];
    string refs[0];

    fun int compatibleBinding(Object value,string id) {
        if(value==null || data.mode(id)=="NODE") return 0;
        value.typeOfInstance().name()=>string kind;
        return data.kind(id)==kind || (kind=="Model3D" && data.kind(id)=="ModelScene/1");
    }

    // Bind an existing resource to the exact instance stored by the timeline.
    fun int bind(Object value, string id) {
        if(!compatibleBinding(value,id)) return 0;
        for(0=>int i;i<bindings.size();i++) if(bindings[i]==value) return 0;
        bindings << value;
        refs << id;
        return 1;
    }

    fun void clearBindings() {
        bindings.clear();
        refs.clear();
    }

    fun int stage(TimelineWriter writer) {
        if(!writer.data.fromJSON(data.toJSON())) return 0;
        for(0=>int i;i<bindings.size();i++) {
            if(!compatibleBinding(bindings[i],refs[i])) return 0;
            writer.objects << bindings[i];
            writer.ids << refs[i];
        }
        return 1;
    }

    fun int putVideo(string id, VideoTimeline value) {
        TimelineWriter writer;
        if(!stage(writer) || !writer.video(id,value,0)) return 0;
        writer.data @=> data;
        return 1;
    }
    fun int putSession(string id, MediaTimelineSession value) {
        TimelineWriter writer;
        if(!stage(writer) || !writer.session(id,value)) return 0;
        writer.data @=> data;
        return 1;
    }
    fun int putMixer(string id, MediaTimelineMixer value) {
        TimelineWriter writer;
        if(!stage(writer) || !writer.mixer(id,value)) return 0;
        writer.data @=> data;
        return 1;
    }
    fun VideoTimeline video(string id, string root) {
        TimelineReader reader;
        data @=> reader.data;
        root => reader.root;
        return reader.video(id,0);
    }
    fun MediaTimelineSession session(string id, string root) {
        TimelineReader reader;
        data @=> reader.data;
        root => reader.root;
        return reader.session(id);
    }
    fun MediaTimelineMixer mixer(string id, string root) {
        TimelineReader reader;
        data @=> reader.data;
        root => reader.root;
        return reader.mixer(id);
    }
}
