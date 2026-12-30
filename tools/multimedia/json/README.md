# JSON media archives

A single archive can mix self-contained snapshots with external assets.
Use a snapshot to preserve a particular edit. Use a reference when the reader
should open the file as it exists at playback time. Reuse an ID in several
links to share a resource.

## Try it

Rebuild the multimedia modules, then run [example.ck](example.ck) from the
repository root. Choose a new relative PNG filename each time.

```bash
export LD_LIBRARY_PATH="$HOME/.local/chuck-deps/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export CHUCK_IMPORT_PATH_SYSTEM="$PWD/build/multimedia-linux/install/chugins"
src/chuck --silent tools/multimedia/json/example.ck:frame.png
```

The example prints JSON and then `Two versions 10 200`. The two numbers are
the red channel before and after the edit. The original lives in JSON, while
the edited image lives in the PNG. The example creates that PNG in the working
directory.

[session_example.ck](session_example.ck) saves an audio session and a cue
in a new gzip file, reopens them and edits a sample through the recovered
session. The cue sees the edited value 0.125 while the original stays at
0.25. Supply a fresh path on each run.

```bash
src/chuck --silent tools/multimedia/json/session_example.ck:take.json.gz
```

Choose the entry point that matches the data you need to keep.

| Import | Use |
|---|---|
| `MediaArchive.ck` | Typed assets, properties, explicit links and native snapshots |
| `TimelineJSON.ck` | Editable sessions, video timelines and mixers via the `data` archive |
| `ProjectJSON.ck` | Timeline operations plus project settings, cues, scene schedules and named runtime bindings |
| `SceneJSON.ck` | Project operations plus optional ChuGL scene libraries and collections |

## ChucK API

Import `MediaTransport` for the native `MediaJSON` class. For typed snapshots
import [MediaArchive.ck](MediaArchive.ck), which extends `MediaJSON` and
imports the corresponding Chugins. Create one archive per document.
These synchronous operations are intended for offline work. Keep file I/O,
encoding and large allocations out of real-time audio processing.

| Operation | Behavior |
|---|---|
| `snapshot(id, object)` | Store an embedded copy through the object's existing codec. |
| `embedFile(id, kind, path)` | Read a file byte for byte. Optional fourth and fifth arguments add one property atomically. |
| `reference(id, kind, relativePath)` | Store a relative path. The file is opened only on explicit resolution. |
| `node(id, kind)` | Create an object with no file, for example a scene. |
| `setProperty(id, key, value)`, `property(id, key)` | Write or read a UTF-8 string. |
| `link(id, role, targetId)`, `target(id, role)` | Name a relationship between existing IDs. Cycles are allowed. |
| `toJSON()`, `fromJSON(json)` | Serialize to a string or replace the archive after validation. |
| `save(path)`, `load(path)` | Write a new JSON file or read one. |
| `count()`, `idAt(index)`, `fieldAt(id, index)` | Enumerate zero-based IDs and raw field names in lexical order. An empty name ends enumeration. |
| `kind(id)`, `mode(id)`, `path(id)` | Read the type, mode (REFERENCE, EMBEDDED or NODE) and stored relative path. |
| `restore(id, root, object)` | Load into an instance of the matching type. Use an empty root for embedded data. |
| `resolve(id, root)` | Return an existing regular file under the supplied directory after canonicalization. |
| `extract(id, destination)` | Write embedded bytes to a new file selected by the caller. |
| `embedBytes(id, kind, bytes)`, `byteCount(id)`, `readBytes(id, bytes)` | Use an int array of bytes (0–255). Allocate the exact destination size. Invalid counts return −1. |
| `openVideo(id, root, destination, clip)` | Load a VideoClip reference or extract an embedded movie to a new file for streaming. Keep that file until playback ends. |

Mutators return 1 for success and 0 for failure. Missing string fields return
an empty string. Check `fieldAt` to distinguish a missing property from an
empty value. Duplicate resource IDs fail. Setting the same property or link
again replaces it. Use a fresh ID for a different version of an asset.

## Snapshot formats

| Kind | Representation |
|---|---|
| RasterImage | Raw PNG plus red, green, blue, opacity and brightness controls when edited |
| RasterLayers | Editable .cklayers stack with groups, masks, image controls and ordered effects |
| RasterSequence | ZIP-compressed multipage TIFF and a comma-separated `delayMs` property |
| VectorImage | SVG, loaded as editable when supported, otherwise as rendered SVG |
| AudioBuffer | Double-precision WAV backup plus gain and balance when edited |
| MidiSequence | Standard MIDI file |
| TextDocument, TextFlow | Native .cktxt and .ckflow documents |
| MusicXMLDocument | MusicXML |
| SubtitleTrack | WebVTT |
| KeyframeCurve | Text curve with outgoing modes and active Bézier handles |
| Model3D | Binary glTF export or a native scene through snapshotScene |
| TextFolio, TextPage | CKFOLIO, with one empty document for standalone page settings |
| TextPdfOptions | Page range, outlines, size limit, bookmarks and links |
| MediaGeometry, MediaTransform2D, MediaDeformation2D | Guides and grid, matrix, displacement grid |
| KeyframeMultiCurve, KeyframeMotionPath, KeyframeSequence | Channels with handles, original control points, timed clips |
| RasterLUT | Domains, knots and color samples |
| VideoAudio | Decoded track samples, channel count and sample rate |

For a reference, use the exact class name as the kind and save any edits
beforehand. For video use `embedFile` or `reference` with kind `VideoClip`.
Other file types can use application-defined kinds and `extract` or `resolve`.

Snapshots inherit the format's limits. A rendered raster does not preserve
layer history. An exported model can change scene structure. Playback position,
open devices and editor state are not captured automatically. Add properties
and links for application state. External files mentioned inside an asset are
not discovered recursively. Choose a self-contained export or archive its
dependencies explicitly. The adapters use temporary paths owned by short-lived
MediaJSON instances. Their internal `scratchPath(extension)` is invalidated on
the next staging call or owner destruction.

## Keep a raster stack editable

Pass the stack itself to `snapshot`. A rendered RasterImage contains only
the composite. The following example assumes a fresh working directory and
the same imports as [example.ck](example.ck).

```chuck
RasterImage image;
RasterLayers stack, copy;
MediaArchive project, reopened;
if (image.importPixels(1,1,[40,40,40,255]) &&
    stack.addLayer(image,"Foreground",0,0)==0 &&
    stack.configureLayerEffect(0,-1,2.0,0.0,1.0,0)==0 &&
    project.snapshot("embedded",stack) &&
    stack.saveNative("scene.cklayers") &&
    project.reference("linked","RasterLayers","scene.cklayers") &&
    reopened.fromJSON(project.toJSON()) &&
    reopened.restore("embedded","",copy)) {
    <<< copy.enableLayerEffect(0,0,0) >>>;
    <<< reopened.restore("linked",".",copy) >>>;
}
```

The embedded copy captures the current stack. The linked copy reads the
external document at restore time. Both paths use the same
[native layer format](../raster/README.md#editable-layer-documents).
Use a reference if Base64 would exceed the JSON budget.

## Wire format

```json
{
  "schema": "tgp.media/1",
  "resources": {
    "scene": {"type": "Scene", "meta.title": "Intro", "link.art": "cover", "link.cue": "cue"},
    "cover": {"type": "RasterImage", "path": "images/cover.png"},
    "cue": {"type": "binary", "base64": "AAH/"}
  }
}
```

Version 1 uses JSON objects and UTF-8 strings. Each resource has a type and
at most one payload field, either path or canonical Base64. Additional fields
use the prefixes `meta.` and `link.`. The reader rejects unknown fields,
duplicate keys, malformed Unicode, embedded NUL, dangling links and unsupported
versions. A failed parse leaves the previous archive intact. No reference is
opened while parsing. Use forward slashes and avoid absolute paths, drive names
and dot components. Only decode trusted media. Archive validation cannot
guarantee that a codec will accept a payload or limit its expanded memory use.

Limits are 4,096 resources, 65,536 resource fields and 256 UTF-8 bytes per ID,
type or property/role name. The JSON input and encoded archive budget are each
256 MiB including structural overhead. Base64 uses about four bytes per three
source bytes. Use references for large recordings and movies.

## Editable projects

Import `TimelineJSON.ck` and use `putSession`, `putVideo` or `putMixer` with
a unique ID and the live object. Each successful call replaces the project's
`data` archive with a staged copy. Save through `project.data.save(path)`.
After loading into `data`, call `session(id, root)`, `video(id, root)` or
`mixer(id, root)`. Check for null before editing or rendering.

Media is embedded by default. To link a file, first call
`project.data.reference("red", "RasterImage", "red.png")` and then
`project.bind(v.sources[2].frames[0], "red")` before exporting the timeline.
Bind the stored instance, since a timeline can copy incoming objects.
See [the timeline test](timelines_test.ck) for playlists, shared nested
timelines, proxies, audio and mixer routing.

For trusted 3D scenes, use `snapshotScene(id, model)` and
`restoreScene(id, root, model)` on MediaArchive. For linked scenes use
`model.saveScene(path)` and kind `ModelScene/1`. This native snapshot uses
Assimp's binary codec, retains hierarchy, model controls and playback, and
omits arbitrary node metadata. Local PNG/JPEG maps under the source directory
are collected once per path (64 MiB each, 192 MiB total). A missing or
unsupported external map fails the export. The binary scene limit is 192 MiB.

Call `compact()` before saving to share identical embedded bytes when it
saves space. IDs and properties stay separate. Archives using this feature
declare `tgp.media/1+shared`. Each `shared` value points directly to an ID
with Base64 data. Older readers require the original schema. Independently,
`saveGzip(path)` and `loadGzip(path)` write and read one gzip member with
the same uncompressed JSON budget. See [the project test](projects_test.ck).

## Project state

Import [ProjectJSON.ck](ProjectJSON.ck) to use timeline operations and the
additional project adapters. Check each return value. A failed staged write
leaves the previous archive in place. Readers return null on failure.

```chuck
@import "./ProjectJSON.ck";

ProjectJSON project, loaded;
AudioWaveProject edit;
AudioBuffer samples;
if (!edit.create(48000) || !samples.importSamples(48000, 1, [0.25, 0.5])) me.exit();
if (edit.addTrack(1, 7).add(samples, 12, "Take") != 0) me.exit();
if (!project.put("cut", edit) || !loaded.data.fromJSON(project.data.toJSON())) me.exit();
loaded.wave("cut", "") @=> AudioWaveProject copy;
if (copy != null) <<< copy.tracks[0].at(0).label >>>;
```

| Write | Read |
|---|---|
| `put(id, value)` for wave projects, export settings and automation | `wave(id, root)`, `waveExport(id)`, `lane(id, root)` |
| `put` for timing, scales and stems | `musicalTime(id)`, `timecode(id)`, `anchor(id)`, `metronome(id)`, `scale(id)`, `stems(id, root)` |
| `put` for model animation and captions | `clipLibrary(id, root)`, `clipSchedule(id, root)`, `caption(id, root)` |
| `put` for publication data | `palette(id)`, `notes(id)`, `folioIndex(id)` |
| `putGroup(id, group, mixerID, mixer)`, `putScene(id, scene, mixerID)` | `group(id, mixer)`, `scene(id, mixer)` on the same restored mixer |
| `putCue(id, cue, sessionID)` for an inactive cue | `clipCue(id, root)` or `clipCue(id, session)` |
| `putImage(id, image, assetID)`, `putVideoLink(id, video, sessionID, assetID)` | `image(id, root, destination)`, `videoLink(id, root, destination)` with an optional fourth session argument |
| `putScore(id, score, metadata, diagnostics)` | `score(id, root, metadata, diagnostics)` through MusicScoreXml. Review conversion diagnostics. |
| `put` for audio/video effect chains and MIDI patches | `audioChain(id)`, `videoChain(id)`, `midiPatch(id)` |

Save the referenced session or mixer first. Use an empty asset ID to embed
the image or movie from its current file, or supply an existing resource ID.
Embedded files that must stay open require a fresh destination path owned
by the caller. A file can remain there if subsequent decoding fails.
Use `bind(instance, id)` for existing media resources before writing.
A single timeline read reuses instances for repeated audio, MIDI, raster and
vector IDs. Independent reads create independent graphs. Pass an already
restored session when several cues or videos must share it.

For live effects and endpoints, call `bindRuntime(name, instance)` before
writing and again with the corresponding local instances before reading.
Only names, order, routing and flags are archived. Missing bindings fail
the read. No executable code, active notes, device handles or caches are
restored. Use `clearRuntime()` to release these bindings.

[SceneJSON.ck](SceneJSON.ck) additionally requires ChuGL. Use `putLibrary`
and `library` for source scenes, unit scale, background and ambient color.
The library recreates geometry and material views from the model. Changes
made solely to live graphics objects require application handling.
`putCollection` and `collection` preserve shared child collections and
resolve members through runtime bindings.

Edited image and audio snapshots reserve `meta.tgp.controls` and
`meta.tgp.control.*`. Existing archives without these fields retain their
original decoding behavior. Earlier readers will see the raw media.
For linked assets, save the desired underlying file before binding it.

The new numeric, LUT, PDF settings and decoded audio snapshots use
`saveNative` and `loadNative` with a type/version tag and little-endian
64-bit integers and finite binary64 values. The native file limit is
192 MiB, subject to the outer JSON budget. VideoAudio stores up to
25,165,808 interleaved samples. Keep larger tracks in their source movie.
Use `.ckfolio` for page and folio references.

## Verification

Run `tools/multimedia/build-and-test-linux.sh --group media-json` on Linux
or select `-Group media-json` in the Windows build script. The suite checks
typed round trips, external resolution, shared IDs, UTF-8, strict input
validation and exclusive creation. Python independently parses the output
and compares extracted binary and video data with the original files.


Run the six JSON groups with `tools/multimedia/build-and-test-linux.sh --mode Local`
or `-Mode Local` on Windows. The `json-project-state` group includes
[project round trips](project_state_test.ck) and independent native file
references. Set `CHUGL_CHUGIN_DIR` to enable the additional
[scene graph probe](scene_json_test.ck).

The `json-robustness` group exercises a 1,024-region project with shared
media, nested video and external audio. It also checks failed writes, invalid
typed roots, malformed JSON and gzip, the 4,096-resource and 65,536-field
boundaries, and a binary payload whose Base64 encoding exceeds 64 MiB.
The large-file test uses a temporary directory and compares extracted bytes
with the original. Initialize a session or timeline with `create` before
saving it. Session, video timeline and mixer roots must use node records.
