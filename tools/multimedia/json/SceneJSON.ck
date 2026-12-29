@import "./ProjectJSON.ck";
@import "../model/ModelSceneLibrary.ck";
@import "../model/ModelSceneCollection.ck";

// Optional ChuGL adapter. Rebuild the views from the scene's model, just
// like ModelSceneLibrary.duplicate. No graphics handles are put on disk.
public class SceneJSON extends ProjectJSON {
    fun int color(MediaArchive archive,string id,string key,vec3 value) {
        return archive.setReal(id,key+".r",value.x) && archive.setReal(id,key+".g",value.y) &&
               archive.setReal(id,key+".b",value.z);
    }
    fun vec3 color(string id,string key) {
        return @(data.realValue(id,key+".r"),data.realValue(id,key+".g"),data.realValue(id,key+".b"));
    }
    fun int sizeAt(string id,string key,int maximum) {
        data.property(id,key)=>string text;
        if(text.length()>4) return -1;
        Std.atoi(text)=>int n;
        if(n<0 || n>maximum || Std.itoa(n)!=text) return -1;
        return n;
    }
    fun int putLibrary(string id,ModelSceneLibrary library) {
        MediaArchive next;
        if(library==null || !next.fromJSON(data.toJSON()) || !next.node(id,"ModelSceneLibrary/1") ||
           !next.setProperty(id,"count",Std.itoa(library.entries.size()))) return 0;
        for(0=>int i;i<library.entries.size();i++) {
            "scene."+i=>string k;
            id+"/"+k=>string key;
            if(library.entries[i]==null || !next.snapshotScene(key,library.entries[i].model) ||
               !next.link(id,k,key) || !next.setReal(id,k+".scale",library.entries[i].unitScale) ||
               !color(next,id,k+".background",library.entries[i].scene.backgroundColor()) ||
               !color(next,id,k+".ambient",library.entries[i].scene.ambient())) return 0;
        }
        next @=> data;
        return 1;
    }
    fun ModelSceneLibrary library(string id,string root) {
        if(data.kind(id)!="ModelSceneLibrary/1") return null;
        sizeAt(id,"count",256)=>int n;
        if(n<0) return null;
        ModelSceneLibrary result;
        for(0=>int i;i<n;i++) {
            "scene."+i=>string k;
            Model3D model;
            color(id,k+".background")=>vec3 background;
            color(id,k+".ambient")=>vec3 ambient;
            if(!(background.magnitude()>=0 && ambient.magnitude()>=0) ||
               !data.restoreScene(data.target(id,k),root,model)) return null;
            result.create(model,data.realValue(id,k+".scale")) @=> GScene scene;
            if(scene==null) return null;
            scene.backgroundColor(background);
            scene.ambient(ambient);
        }
        return result;
    }

    // One table entry per collection, even when several parents share it.
    fun int putCollection(string id,ModelSceneCollection group) {
        MediaArchive next;
        ModelSceneCollection @ groups[0];
        if(group==null || !ModelSceneCollection.walk(group,groups) ||
           !next.fromJSON(data.toJSON()) || !next.node(id,"ModelSceneCollection/1") ||
           !next.setProperty(id,"count",Std.itoa(groups.size()))) return 0;
        for(0=>int i;i<groups.size();i++) {
            groups[i] @=> ModelSceneCollection item;
            "group."+i+"."=>string k;
            if(!next.setProperty(id,k+"members",Std.itoa(item.objectCount())) ||
               !next.setProperty(id,k+"children",Std.itoa(item.collectionCount()))) return 0;
            for(0=>int j;j<item.objectCount();j++) {
                runtimeName(item.objectAt(j))=>string name;
                if(name=="" || !next.setProperty(id,k+"member."+j,name)) return 0;
            }
            for(0=>int j;j<item.collectionCount();j++) {
                0=>int index;
                while(index<groups.size() && groups[index]!=item.collectionAt(j)) index++;
                if(index==groups.size() || !next.setProperty(id,k+"child."+j,Std.itoa(index))) return 0;
            }
        }
        next @=> data;
        return 1;
    }
    fun ModelSceneCollection collection(string id) {
        if(data.kind(id)!="ModelSceneCollection/1") return null;
        sizeAt(id,"count",4096)=>int n;
        if(n<1) return null;
        ModelSceneCollection groups[n];
        for(0=>int i;i<n;i++) {
            "group."+i+"."=>string k;
            sizeAt(id,k+"members",4096)=>int members;
            sizeAt(id,k+"children",4096)=>int children;
            if(members<0 || children<0) return null;
            for(0=>int j;j<members;j++) {
                data.property(id,k+"member."+j)=>string name;
                if(!groups[i].addObject(runtimeValue(name,"GGen") $ GGen)) return null;
            }
            for(0=>int j;j<children;j++) {
                sizeAt(id,k+"child."+j,n-1)=>int index;
                if(index<0 || !groups[i].addCollection(groups[index])) return null;
            }
        }
        ModelSceneCollection @ visited[0];
        if(!ModelSceneCollection.walk(groups[0],visited) || visited.size()!=n) return null;
        return groups[0];
    }
}
