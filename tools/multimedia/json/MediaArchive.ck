// Use the codecs already provided by the multimedia modules.
@import "MediaTransport";
@import "RasterIO";
@import "VectorIO";
@import "AudioIO";
@import "MidiFileIO";
@import "TextIO";
@import "MusicXMLIO";
@import "SubtitleIO";
@import "KeyframeIO";
@import "ModelIO";
@import "VideoIO";

public class MediaArchive extends MediaJSON {
    // The local scratch owner keeps temporary files alive through load().
    fun string inputPath(string id, string root, string suffix, MediaJSON owner) {
        if (mode(id) == "REFERENCE") return resolve(id, root);
        if (mode(id) != "EMBEDDED") return "";
        owner.scratchPath(suffix) => string file;
        if (file != "" && extract(id, file)) return file;
        return "";
    }

    fun int snapshot(string id, RasterImage value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("png") => string file;
        return file != "" && value.save(file) && embedFile(id, "RasterImage", file);
    }

    fun int restore(string id, string root, RasterImage value) {
        if (value == null || kind(id) != "RasterImage") return 0;
        MediaJSON owner;
        inputPath(id, root, "png", owner) => string file;
        return file != "" && value.load(file);
    }

    // TIFF keeps independent RGBA pages. Store exact millisecond delays separately.
    fun int snapshot(string id, RasterSequence value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("tiff") => string file;
        if (file == "" || !value.save(file, 1)) return 0;
        "" => string delays;
        for (0 => int i; i < value.count(); i++) {
            if (i > 0) "," +=> delays;
            Std.itoa(value.delayMs(i)) +=> delays;
        }
        // Keep the new resource and its timing together on failure.
        return embedFile(id, "RasterSequence", file, "delayMs", delays);
    }

    fun int restore(string id, string root, RasterSequence value) {
        if (value == null || kind(id) != "RasterSequence") return 0;
        MediaJSON owner;
        inputPath(id, root, "tiff", owner) => string file;
        if (file == "") return 0;
        property(id, "delayMs") => string delays;
        if (delays == "") return value.load(file);
        RasterSequence pages;
        if (!pages.load(file) || delays.length() > 7 * pages.count()) return 0;
        int times[0];
        0 => int start;
        for (0 => int i; i <= delays.length(); i++) {
            if (i < delays.length() && delays.charAt(i) != 44) continue;
            if (i == start || i - start > 6) return 0;
            delays.substring(start, i - start) => string token;
            Std.atoi(token) => int delayValue;
            if (delayValue < 0 || delayValue > 655350 || Std.itoa(delayValue) != token) return 0;
            times << delayValue;
            i + 1 => start;
        }
        if (times.size() != pages.count()) return 0;
        RasterImage page;
        value.clear();
        for (0 => int i; i < times.size(); i++)
            if (!pages.page(i, page) || !value.append(page, times[i])) return 0;
        return 1;
    }

    fun int snapshot(string id, VectorImage value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("svg") => string file;
        return file != "" && value.save(file) && embedFile(id, "VectorImage", file);
    }

    fun int restore(string id, string root, VectorImage value) {
        if (value == null || kind(id) != "VectorImage") return 0;
        MediaJSON owner;
        inputPath(id, root, "svg", owner) => string file;
        return file != "" && (value.loadEditable(file) || value.load(file));
    }

    fun int snapshot(string id, AudioBuffer value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("wav") => string file;
        return file != "" && value.saveBackup(file) && embedFile(id, "AudioBuffer", file);
    }

    fun int restore(string id, string root, AudioBuffer value) {
        if (value == null || kind(id) != "AudioBuffer") return 0;
        MediaJSON owner;
        inputPath(id, root, "wav", owner) => string file;
        return file != "" && value.load(file);
    }

    fun int snapshot(string id, MidiSequence value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("mid") => string file;
        return file != "" && value.save(file) && embedFile(id, "MidiSequence", file);
    }

    fun int restore(string id, string root, MidiSequence value) {
        if (value == null || kind(id) != "MidiSequence") return 0;
        MediaJSON owner;
        inputPath(id, root, "mid", owner) => string file;
        return file != "" && value.load(file);
    }

    fun int snapshot(string id, RasterLayers value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("cklayers") => string file;
        return file != "" && value.saveNative(file) && embedFile(id, "RasterLayers", file);
    }

    fun int restore(string id, string root, RasterLayers value) {
        if (value == null || kind(id) != "RasterLayers") return 0;
        MediaJSON owner;
        inputPath(id, root, "cklayers", owner) => string file;
        return file != "" && value.loadNative(file);
    }

    fun int snapshot(string id, TextDocument value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("cktxt") => string file;
        return file != "" && value.saveNative(file) && embedFile(id, "TextDocument", file);
    }

    fun int restore(string id, string root, TextDocument value) {
        if (value == null || kind(id) != "TextDocument") return 0;
        MediaJSON owner;
        inputPath(id, root, "cktxt", owner) => string file;
        return file != "" && value.loadNative(file);
    }

    fun int snapshot(string id, TextFlow value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("ckflow") => string file;
        return file != "" && value.saveNative(file) && embedFile(id, "TextFlow", file);
    }

    fun int restore(string id, string root, TextFlow value) {
        if (value == null || kind(id) != "TextFlow") return 0;
        MediaJSON owner;
        inputPath(id, root, "ckflow", owner) => string file;
        return file != "" && value.loadNative(file);
    }

    fun int snapshot(string id, MusicXMLDocument value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("musicxml") => string file;
        return file != "" && value.save(file) && embedFile(id, "MusicXMLDocument", file);
    }

    fun int restore(string id, string root, MusicXMLDocument value) {
        if (value == null || kind(id) != "MusicXMLDocument") return 0;
        MediaJSON owner;
        inputPath(id, root, "musicxml", owner) => string file;
        return file != "" && value.load(file);
    }

    fun int snapshot(string id, SubtitleTrack value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("vtt") => string file;
        return file != "" && value.save(file) && embedFile(id, "SubtitleTrack", file);
    }

    fun int restore(string id, string root, SubtitleTrack value) {
        if (value == null || kind(id) != "SubtitleTrack") return 0;
        MediaJSON owner;
        inputPath(id, root, "vtt", owner) => string file;
        return file != "" && value.load(file);
    }

    fun int snapshot(string id, KeyframeCurve value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("curve") => string file;
        return file != "" && value.save(file) && embedFile(id, "KeyframeCurve", file);
    }

    fun int restore(string id, string root, KeyframeCurve value) {
        if (value == null || kind(id) != "KeyframeCurve") return 0;
        MediaJSON owner;
        inputPath(id, root, "curve", owner) => string file;
        return file != "" && value.load(file);
    }

    fun int snapshotScene(string id, Model3D value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("ckscene") => string file;
        return file != "" && value.saveScene(file) && embedFile(id, "ModelScene/1", file);
    }

    fun int restoreScene(string id, string root, Model3D value) {
        if (value == null || kind(id) != "ModelScene/1") return 0;
        MediaJSON owner;
        inputPath(id, root, "ckscene", owner) => string file;
        return file != "" && value.loadScene(file);
    }

    fun int snapshot(string id, Model3D value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("modelExport") => string file;
        return file != "" && value.save(file) && embedFile(id, "Model3D", file);
    }

    fun int restore(string id, string root, Model3D value) {
        if (value == null || kind(id) != "Model3D") return 0;
        MediaJSON owner;
        inputPath(id, root, "glb", owner) => string file;
        return file != "" && value.load(file);
    }

    // A clip streams from disk. The caller owns the extracted file.
    fun int openVideo(string id, string root, string destination, VideoClip clip) {
        if (clip == null || kind(id) != "VideoClip") return 0;
        if (mode(id) == "REFERENCE") {
            resolve(id, root) => string file;
            return file != "" && clip.load(file);
        }
        return extract(id, destination) && clip.load(destination);
    }
}
