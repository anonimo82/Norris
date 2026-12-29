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
@import "MediaGeometry";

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
        if (file == "") return 0;
        if (value.red()==1 && value.green()==1 && value.blue()==1 &&
            value.opacity()==1 && value.brightness()==0)
            return value.save(file) && embedFile(id, "RasterImage", file);
        RasterImage raw;
        if (!raw.copyFrom(value, 0)) return 0;
        raw.reset();
        return raw.save(file) && embedControlled(id, "RasterImage", file,
            [value.red(), value.green(), value.blue(), value.opacity(), value.brightness()]);
    }

    fun int restore(string id, string root, RasterImage value) {
        if (value == null || kind(id) != "RasterImage") return 0;
        MediaJSON owner;
        inputPath(id, root, "png", owner) => string file;
        if (file == "") return 0;
        if (property(id,"tgp.controls")=="") return value.load(file);
        if (property(id,"tgp.controls")!="1") return 0;
        RasterImage staged;
        if (!staged.load(file)) return 0;
        realValue(id,"tgp.control.0") => float c0;
        if (staged.red(c0)!=c0) return 0;
        realValue(id,"tgp.control.1") => float c1;
        if (staged.green(c1)!=c1) return 0;
        realValue(id,"tgp.control.2") => float c2;
        if (staged.blue(c2)!=c2) return 0;
        realValue(id,"tgp.control.3") => float c3;
        if (staged.opacity(c3)!=c3) return 0;
        realValue(id,"tgp.control.4") => float c4;
        if (staged.brightness(c4)!=c4) return 0;
        return value.copyFrom(staged, 1);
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
        if (file == "" || !value.saveBackup(file)) return 0;
        if (value.gain()==1 && value.balance()==0) return embedFile(id, "AudioBuffer", file);
        return embedControlled(id, "AudioBuffer", file, [value.gain(), value.balance()]);
    }

    fun int restore(string id, string root, AudioBuffer value) {
        if (value == null || kind(id) != "AudioBuffer") return 0;
        MediaJSON owner;
        inputPath(id, root, "wav", owner) => string file;
        if (file == "") return 0;
        if (property(id,"tgp.controls")=="") return value.load(file);
        if (property(id,"tgp.controls")!="1") return 0;
        AudioBuffer staged;
        if (!staged.load(file)) return 0;
        realValue(id,"tgp.control.0") => float c0;
        if (staged.gain(c0)!=c0) return 0;
        realValue(id,"tgp.control.1") => float c1;
        if (staged.balance(c1)!=c1) return 0;
        return value.copyFrom(staged);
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

    fun int snapshot(string id, TextFolio value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("ckfolio") => string file;
        return file != "" && value.saveNative(file) && embedFile(id, "TextFolio", file);
    }

    fun int restore(string id, string root, TextFolio value) {
        if (value == null || kind(id) != "TextFolio") return 0;
        MediaJSON owner;
        inputPath(id, root, "ckfolio", owner) => string file;
        return file != "" && value.loadNative(file);
    }

    fun int snapshot(string id, TextPage value) {
        if (value == null || kind(id) != "") return 0;
        TextFolio folio;
        TextDocument body;
        if (!folio.insertPage(0, body, value)) return 0;
        MediaJSON owner;
        owner.scratchPath("ckfolio") => string file;
        return file != "" && folio.saveNative(file) && embedFile(id, "TextPage", file);
    }

    fun int restore(string id, string root, TextPage value) {
        if (value == null || kind(id) != "TextPage") return 0;
        MediaJSON owner;
        inputPath(id, root, "ckfolio", owner) => string file;
        TextFolio folio;
        TextDocument body;
        return file != "" && folio.loadNative(file) && folio.pages()==1 && folio.getPage(0, body, value);
    }

    fun int snapshot(string id, TextPdfOptions value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("ckstate") => string file;
        return file != "" && value.saveNative(file) && embedFile(id, "TextPdfOptions", file);
    }

    fun int restore(string id, string root, TextPdfOptions value) {
        if (value == null || kind(id) != "TextPdfOptions") return 0;
        MediaJSON owner;
        inputPath(id, root, "ckstate", owner) => string file;
        return file != "" && value.loadNative(file);
    }

    fun int snapshot(string id, RasterLUT value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("ckstate") => string file;
        return file != "" && value.saveNative(file) && embedFile(id, "RasterLUT", file);
    }

    fun int restore(string id, string root, RasterLUT value) {
        if (value == null || kind(id) != "RasterLUT") return 0;
        MediaJSON owner;
        inputPath(id, root, "ckstate", owner) => string file;
        return file != "" && value.loadNative(file);
    }

    fun int snapshot(string id, MediaGeometry value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("ckstate") => string file;
        return file != "" && value.saveNative(file) && embedFile(id, "MediaGeometry", file);
    }

    fun int restore(string id, string root, MediaGeometry value) {
        if (value == null || kind(id) != "MediaGeometry") return 0;
        MediaJSON owner;
        inputPath(id, root, "ckstate", owner) => string file;
        return file != "" && value.loadNative(file);
    }

    fun int snapshot(string id, MediaTransform2D value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("ckstate") => string file;
        return file != "" && value.saveNative(file) && embedFile(id, "MediaTransform2D", file);
    }

    fun int restore(string id, string root, MediaTransform2D value) {
        if (value == null || kind(id) != "MediaTransform2D") return 0;
        MediaJSON owner;
        inputPath(id, root, "ckstate", owner) => string file;
        return file != "" && value.loadNative(file);
    }

    fun int snapshot(string id, MediaDeformation2D value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("ckstate") => string file;
        return file != "" && value.saveNative(file) && embedFile(id, "MediaDeformation2D", file);
    }

    fun int restore(string id, string root, MediaDeformation2D value) {
        if (value == null || kind(id) != "MediaDeformation2D") return 0;
        MediaJSON owner;
        inputPath(id, root, "ckstate", owner) => string file;
        return file != "" && value.loadNative(file);
    }

    fun int snapshot(string id, KeyframeMultiCurve value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("ckstate") => string file;
        return file != "" && value.saveNative(file) && embedFile(id, "KeyframeMultiCurve", file);
    }

    fun int restore(string id, string root, KeyframeMultiCurve value) {
        if (value == null || kind(id) != "KeyframeMultiCurve") return 0;
        MediaJSON owner;
        inputPath(id, root, "ckstate", owner) => string file;
        return file != "" && value.loadNative(file);
    }

    fun int snapshot(string id, KeyframeMotionPath value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("ckstate") => string file;
        return file != "" && value.saveNative(file) && embedFile(id, "KeyframeMotionPath", file);
    }

    fun int restore(string id, string root, KeyframeMotionPath value) {
        if (value == null || kind(id) != "KeyframeMotionPath") return 0;
        MediaJSON owner;
        inputPath(id, root, "ckstate", owner) => string file;
        return file != "" && value.loadNative(file);
    }

    fun int snapshot(string id, KeyframeSequence value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("ckstate") => string file;
        return file != "" && value.saveNative(file) && embedFile(id, "KeyframeSequence", file);
    }

    fun int restore(string id, string root, KeyframeSequence value) {
        if (value == null || kind(id) != "KeyframeSequence") return 0;
        MediaJSON owner;
        inputPath(id, root, "ckstate", owner) => string file;
        return file != "" && value.loadNative(file);
    }

    fun int snapshot(string id, VideoAudio value) {
        if (value == null || kind(id) != "") return 0;
        MediaJSON owner;
        owner.scratchPath("ckstate") => string file;
        return file != "" && value.saveNative(file) && embedFile(id, "VideoAudio", file);
    }

    fun int restore(string id, string root, VideoAudio value) {
        if (value == null || kind(id) != "VideoAudio") return 0;
        MediaJSON owner;
        inputPath(id, root, "ckstate", owner) => string file;
        return file != "" && value.loadNative(file);
    }
}
