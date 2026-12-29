@import "./SceneJSON.ck";
fun void verify(int ok,string label) {
    if(!ok) { <<< "FAIL",label >>>; me.exit(); }
    <<< "PASS",label >>>;
}
SceneJSON a,b;
ModelSceneCollection group,left,right,shared;
GGen member;
verify(group.addCollection(left) && group.addCollection(right) && left.addCollection(shared) &&
       right.addCollection(shared) && shared.addObject(member),"build graph");
verify(!a.putCollection("tree",group) && a.bindRuntime("node",member) &&
       a.putCollection("tree",group),"bind member");
Model3D model;
ModelSceneLibrary library;
verify(model.load("scene.gltf") && library.create(model,0.5)!=null,"load model");
library.entries[0].scene.backgroundColor(@(0.125,0.25,0.5));
verify(a.putLibrary("lib",library) && b.data.fromJSON(a.data.toJSON()),"library");
verify(b.collection("tree")==null && b.bindRuntime("node",member),"require runtime link");
b.collection("tree") @=> ModelSceneCollection result;
verify(result!=null && result.children[0].children[0]==result.children[1].children[0] &&
       result.children[0].children[0].members[0]==member,"shared identity");
b.library("lib","") @=> ModelSceneLibrary copy;
verify(copy!=null && copy.entries[0].unitScale==0.5 && copy.entries[0].bridge.geometryViews.size()>0 &&
       copy.entries[0].bridge.appearances.size()>0,"rebuild views");
verify(copy.entries[0].scene.backgroundColor().y==0.25 &&
       copy.entries[0].scene.camera()!=library.entries[0].scene.camera(),"environment");
verify(b.data.setProperty("tree","group.0.child.0","0") && b.collection("tree")==null,"reject cycle");
