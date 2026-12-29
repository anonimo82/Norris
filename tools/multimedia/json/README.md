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
| RasterImage | PNG |
| RasterLayers | Editable .cklayers stack with groups, masks, image controls and ordered effects |
| RasterSequence | ZIP-compressed multipage TIFF and a comma-separated `delayMs` property |
| VectorImage | SVG, loaded as editable when supported, otherwise as rendered SVG |
| AudioBuffer | Double-precision WAV backup |
| MidiSequence | Standard MIDI file |
| TextDocument, TextFlow | Native .cktxt and .ckflow documents |
| MusicXMLDocument | MusicXML |
| SubtitleTrack | WebVTT |
| KeyframeCurve | Text curve with outgoing modes and active Bézier handles |
| Model3D | Binary glTF export |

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

## Verification

Run `tools/multimedia/build-and-test-linux.sh --group media-json` on Linux
or select `-Group media-json` in the Windows build script. The suite checks
typed round trips, external resolution, shared IDs, UTF-8, strict input
validation and exclusive creation. Python independently parses the output
and compares extracted binary and video data with the original files.
