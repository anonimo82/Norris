"""Generate stage-1 removal in a disposable copy of ChuGL 59e7d2ce.
Run ONLY inside an isolated copy of the baseline. No build yet.
The five source hashes and all replacement anchors must match.
"""
from pathlib import Path
import hashlib

root = Path("src")
hashes = {
    "app.cpp": "cc956ce29649918dc606b945d173d29485f48dbffae7932e6736198bff540d55",
    "ChuGL.cpp": "259bf39585501b395e7e22576c791d95322fd17607b4aca373637ad94c26a787",
    "sg_command.cpp": "d4a071beab1e82560bb40aee1bf97945c494e5c02945cadfee0bbff1f91d3547",
    "sg_command.h": "4428b45f31d64d44cbc53ba491ccea0b1e253d43378540367a18d0bbf7c4abe7",
    "graphics.h": "d11baf2bcfa46fbbcd3c922345d0ccca03537550428a2eacd9035085b09520ff",
}
original = {}
for name, expected in hashes.items():
    data = (root / name).read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise SystemExit("Baseline mismatch: " + name)
    original[name] = data.decode("utf-8")
modified = {}
def edit(name, fn):
    modified[name] = fn(original[name])
def cut(s, a, b):
    if s.count(a) != 1:
        raise ValueError("Missing or repeated anchor: " + a)
    i = s.index(a)
    j = s.index(b, i + len(a))
    return s[:i] + s[j:]
def rep(s, a, b=""):
    if s.count(a) != 1:
        raise ValueError("Missing or repeated anchor: " + a)
    return s.replace(a, b)
def app(s):
    s = cut(s, "#include <imgui/backends/imgui_impl_glfw.h>", "#include <nanotime/nanotime.h>")
    s = cut(s, "// Usage:\n//  static ImDrawDataSnapshot", "struct TickStats")
    s = rep(s, "static bool resized_this_frame = false;\n")
    s = rep(s, "    // imgui\n    bool imgui_disabled = false;\n\n")
    s = cut(s, "        { // initialize imgui", "        { // set window callbacks")
    s = cut(s, "        // Setup ImGui Platform/Renderer backends", "        int width, height;")
    s = cut(s, "        // initialize imgui frame", "        // main loop")
    s = cut(s, "        // destroy imgui", "        // destroy window")
    s = rep(s, "        bool do_ui = !app->imgui_disabled;\n")
    s = cut(s, "            // u64 critical_start = stm_now();", "            CHUGL_Zero_MouseDeltasAndClickState();")
    s = cut(s, "            if (do_ui) {", "            // physics")
    s = cut(s, "        // handle window resize (special case", "        {\n            resized_this_frame = false;")
    s = rep(s, "        {\n            resized_this_frame = false;", "        // Resize before acquiring the next surface texture.\n        {")
    s = rep(s, "                resized_this_frame  = true;\n")
    s = rep(s, "        // and with imgui pass\n")
    s = cut(s, "        // imgui render pass", "        GraphicsContext::presentFrame")
    s = rep(s, "        // causes inconsistent crash on window resize\n        // ImGui_ImplWGPU_InvalidateDeviceObjects();\n\n")
    a = "        ImGuiIO& io = ImGui::GetIO();\n        if (io.WantCaptureMouse) return;\n\n"
    if s.count(a) != 3:
        raise ValueError("Unexpected mouse capture filter count")
    s = s.replace(a, "")
    s = cut(s, "        case SG_COMMAND_UI_DISABLED: {", "        // b2 ----------------------")
    return s

edit("app.cpp", app)
edit("ChuGL.cpp", lambda s: rep(rep(s, '#include "ulib_imgui.cpp"\n'), "    ulib_imgui_query(QUERY);\n"))
edit("sg_command.h", lambda s: rep(rep(rep(s, "    // UI\n    SG_COMMAND_UI_DISABLED,\n\n"), "// UI commands ---------------------------------------------------------\n\nstruct SG_Command_UI_Disabled : public SG_Command {\n    bool disabled;\n};\n\n"), "// UI -------------------------------------------------------------------\nvoid CQ_PushCommand_UI_Disabled(bool disabled);\n\n"))
edit("sg_command.cpp", lambda s: cut(s, "void CQ_PushCommand_UI_Disabled(bool disabled)", "void CQ_PushCommand_ComponentUpdateName"))
edit("graphics.h", lambda s: rep(s, "WGPUTextureView backbufferView; // still need this for imgui", "WGPUTextureView backbufferView;"))

# All transformations validated before writing.
for name, contents in modified.items():
    (root / name).write_bytes(contents.encode("utf-8"))
print("Stage 1 generated; build and full removal remain pending.")
