# Code assistance in miniAudicle for Qt

The editor can suggest ChucK types and members, show function signatures and report a compiler error before you add a shred. You can try it with the audio VM stopped. This guide applies to the Qt editor. The native Cocoa editor has a separate implementation.

## Try it in a new tab

```chuck
fun void tune(SinOsc voice, float hz)
{
    hz => voice.freq;
}

SinOsc voices[2];
tune(voices[0], 440);
```

1. Inside the function, type `voice.` on a new line. The list includes `freq` inherited from `Osc`. Press Escape to dismiss the list.
2. After the array declaration, type `voices[0].fr`. Press Tab to accept the selected name.
3. Type `tune(` to see the signature. A comma advances the highlighted parameter in a simple call.
4. Type `100::` for duration units. Type `me.` for shred methods.
5. Temporarily change `voice.freq` to `voice.unknown`. Pause for about a second. Hover over the marked line or press F8 to read the compiler message. Editing the code clears the previous result.

## Editor commands

Right-click the editor to see the available commands. Shortcuts apply while the editor has focus.

| Shortcut | Action |
| --- | --- |
| Ctrl+Space | Request completion at the cursor. Automatic suggestions also appear after two identifier characters or a dot. |
| F12 | Jump to a recognized declaration in this document or an imported local source file. |
| Ctrl+Shift+O | List classes, functions and methods in source order. Choose one to jump to it. |
| Shift+F12 | Find scoped references or inspect text matches for an unresolved name. |
| F2 | Rename a variable or parameter, or preview a class, function or member rename. |
| Ctrl+Shift+M | Show or hide the Problems panel. |
| F8 / Shift+F8 | Visit the next or previous problem. |
| Ctrl+. | Apply the suggested replacement on the current line or selected problem. |

Hover over a recognized name for its declared type, signatures or documentation supplied by ChucK or the plugin. Some APIs supply no description.

Under **Code Assistance**, you can switch **Live Diagnostics** off or enable **Insert Parentheses on Completion**. Both settings apply to the current editor until you close it. Parenthesis insertion defaults to off. When enabled, accepting a callable name inserts an empty pair and places the cursor inside it. **Insert Snippet** provides an oscillator, a time loop and a function. A snippet replaces the current selection and can be undone in one step.

## Problems panel

Open **Window → Problems** or press **Ctrl+Shift+M**. The panel groups results in tab order and shows the document, line, column, message and suggested replacement. Line and column numbers start at one. When a dependency fails, the document column shows the importing tab and the module path. Double-click a row or press Enter to visit the reported location. **F8** and **Shift+F8** wrap across open tabs.

Try the following example in one tab.

```chuck
SinOsc osc;
osc.freg(440);
```

Open another tab and type `SinOcs tone;`. After a short pause, the panel should show both mistakes. Select the first row and press **Ctrl+.** to replace `freg` with `freq`. You can also right-click the row and choose **Apply Suggested Correction**, or use the shortcut on the marked line in the editor. Each replacement is one undoable edit. Corrections never save the file.

The editor looks for a unique candidate within one insertion, deletion, substitution or adjacent transposition of an unknown type, variable or member name. Identifiers shorter than three characters, ambiguous matches and errors in dependencies viewed from the importing tab receive no automatic suggestion. Visit the dependency itself to see its own suggestions. Check the proposed name before applying it.

Editing a document clears its old results immediately. Live diagnostics also recheck importing documents when an open dependency changes. Closing a tab removes its results. Disable **Live Diagnostics** in the editor context menu to stop checks for one tab. Hiding the panel leaves checking enabled.

Before compiling, the editor checks the active document and its resolved local imports for unmatched parentheses, brackets and braces, unterminated strings and character literals, and unclosed block comments. Delimiters inside comments and quoted literals, including backtick strings, are ignored. Each check lists up to 100 structural problems across the document and its dependencies. The editor marks the import line for a dependency problem. The Problems panel shows the file and position inside the dependency, and **F8** opens that location.

Once these checks pass and imports resolve, the editor displays the locations returned by the compiler, combining related messages at a single location. The compiler can stop after its first blocking error in each document. Fixing that error may reveal more on the next check.

## Find references and rename

Place the caret on a declaration or use of a variable and press **Shift+F12**. The list includes its declaration. When the editor cannot identify a supported declaration, the **Text matches only** label indicates a word search across the document. That fallback never drives a rename.

```chuck
int count;
count++;
fun void display(int count) { <<< count >>>; }
<<< "count", count >>>;
```

Press **F2** on the first `count`. The prompt reports three places. Enter `total` to change the declaration, increment and final variable reference. The parameter, its use inside the function and the quoted string keep their original spelling. Undo once to revert the whole change.

For variables and parameters, the editor tracks brace scopes and ignores comments, quoted text and names after a dot. Explicitly global variables are excluded. Simple local declarations such as `SinOsc osc, bank[2];` track each name and its array dimensions separately. An index declared in a `for` header stays in scope through its braced body. After the closing brace, the editor resolves the outer declaration again. Unbraced control flow and incomplete code may defeat scope detection.

### Rename across local imports

**Shift+F12** searches the current document and the local source files reachable through its imports for recognized classes, functions, methods and fields. Selecting an imported result opens the destination. You can also start at a public class or member declaration. The editor checks other open, uniquely identified writable tabs in the same window for direct or indirect imports of the defining file. It resolves each caller against its own import tree. Closed callers, untitled tabs, incomplete import trees and callers outside the supported local import paths can be missed. Open the callers you want to check before using **Shift+F12** or **F2**.

With the three files in [Navigate a dependency chain](#navigate-a-dependency-chain), place the caret on `play` in `main.ck` and press **F2**. Enter `playNote`. Check the preview for the call in `main.ck` and the declaration in `Lead.ck`. Cancel to leave the text untouched or accept to edit the affected tabs. Renaming a class leaves filenames and quoted import paths intact.

* Save imported documents before starting. The search uses saved dependencies, the active editor buffer and the current text of open callers. If an affected tab is unavailable, read-only or differs from the preview snapshot, the operation stops before applying edits. Some tabs may already have opened.
* Changes remain unsaved. Review and save each affected tab. Save each edited dependency before running the program. To revert the operation, undo once in each changed tab.
* Overloads declared by the same owner are renamed together. Inherited calls can resolve to the base declaration. Overrides are separate symbols. Check overrides and callers outside the import tree manually.
* The editor rejects invalid identifiers, common reserved names, known types and names already used in affected documents. This conservative check may reject a name used in an unrelated scope.
* Resolution uses the editor outline. Complex receivers, shadowing, ambiguous declarations and incomplete imports can lead to missing or incorrect matches. Review the preview before applying edits. Native plugin symbols do not have editable ChucK source declarations.

## Modules and search paths

Enable ChuGins in Preferences. Add only directories and files you trust. Native plugins run in a separate process with the same permissions as miniAudicle. A separate process can contain crashes but provides no security sandbox. Loading a plugin may run its initialization code, including during automatic checks. The editor never runs the document as a shred.

For a sibling Linux build of the multimedia plugins, add the absolute path of `../chuck/build/multimedia-linux/install/chugins` to the ChuGin search paths. The selected folder must contain Linux binaries compatible with the embedded ChucK version. Building miniAudicle alone does not build these plugins.

```chuck
@import "AudioIO"
AudioIO.channels("example.wav") => int channels;
```

Type the opening quote after `@import` for filenames. Both `"AudioIO"` and `"AudioIO.chug"` work for indexing. After a short pause, type `AudioIO.` to see its static methods. The example needs a real audio file only if you execute it.

* ChucK loads its system plugins and individually configured native files when indexing is enabled. Quoted native imports are matched against configured user and package directories. The filename menu lists immediate directory entries.
* For local source imports, save your document next to a file such as `Lead.ck` that defines `public class Lead`. After `@import "Lead.ck"`, type `Lead synth;` and then `synth.`. The editor follows quoted local imports recursively, relative to each importing file. Unsaved documents use the working directory. The Qt editor reads unsaved edits from a uniquely open, writable dependency tab for completion and live diagnostics. Rename previews still use saved dependencies.

### Navigate a dependency chain

Save these three files in one directory. Start with `Lead.ck`.

```chuck
public class Lead
{
    fun void play() { 100::ms => now; }
}
```

In `Voice.ck`, import the base class.

```chuck
@import "Lead.ck"
public class Voice extends Lead {}
```

In `main.ck`, use the inherited method.

```chuck
@import "Voice.ck"
Voice v;
v.play();
```

Press F12 on `Voice` in the declaration to open `Voice.ck`, or on `play` to open its definition in `Lead.ck`. The editor reuses an existing tab and preserves unsaved edits. Allow a short pause after edits for the dependency snapshot to update. Lockdown mode prevents opening another file through this command.

Try replacing `play` with `missing` in the call. The compiler marks the error in `main.ck`. If a dependency itself has an error, the editor marks the corresponding import line in `main.ck`. Press F8 to see the dependency path and location. A circular dependency also marks the import line.

The editor reads local files under the main document directory, checking canonical paths. To keep background work bounded, the resolver accepts up to 1 MiB per dependency, 4 MiB total, 256 import directives and a maximum active path depth of 32 files. Repeated dependencies are loaded once. Imports outside this tree, unsupported syntax and over-limit dependencies can leave the outline incomplete and suppress diagnostics.
* A watched native plugin change schedules a refresh. After moving a library, updating system plugins or changing search paths, edit the document to refresh it. Restart the application if a cached system index still describes an older build.

## Completion after overloaded calls

The editor uses the number of arguments and their known types to select the return type of an overloaded function or method. Try these declarations in a new tab.

```chuck
fun Event pick(int n) { Event e; return e; }
fun SinOsc pick(float n) { SinOsc s; return s; }
```

Type `pick(1).` to see Event members such as `signal`, or `pick(1.5).` for oscillator members such as `freq`. Declared variables and simple integer, decimal and string literals participate in matching. An exact match takes precedence over conversion from int to float. When equally good candidates return different types, the editor withholds member suggestions until it can distinguish them.

### Nested calls and type inference

With the two overloads above, add the following code.

```chuck
fun float mixHz(float a, float b) { return a+b; }
pick(mixHz(1, 2)) @=> auto voice;
voice.freq();
```

Type `pick(mixHz(1, 2)).` or `voice.` to see oscillator members. The editor uses the declared return type of `mixHz` to select the float overload. Commas inside nested calls and quoted strings do not separate the outer arguments. Method returns such as `pick(voice.freq())` and indexed values such as `grid[1][0]` also participate in matching.

Calls can span several lines. Typing a comma on a continuation line updates the signature hint for the enclosing call. Try typing a dot after the closing parenthesis in this example.

```chuck
pick(
    mixHz(2,
          3)
)
```

The editor also infers argument types from common arithmetic expressions, scientific notation, explicit casts and time calculations. For example, `pick(2 + 3.0 * 4)` selects the float overload, while `pick((2 + 3.0) $ int)` selects the integer overload. Dividing `now` by `1::second` yields a float.

For `auto` declarations, the editor can infer the element type of an array literal when all elements have the same known type. It also tracks each dimension of array parameters. Inside a function with a `SinOsc grid[][]` parameter, typing `grid[0][1].` shows oscillator members.

For class arguments, the editor tries exact matches, numeric promotion, base classes, then base classes with numeric promotion. When several base classes match in the same pass, the smallest total inheritance distance wins. For example, if `Leaf` extends `Child` and `Child` extends `Parent`, passing a `Leaf` selects the `Child` overload over the `Parent` overload.

## Using the running VM

Start the virtual machine and add the following silent program in one document.

```chuck
public class LiveVoice
{
    fun void triggerNote() {}
}
global SinOsc liveOsc;
int privateNumber;
1::minute => now;
```

Open a second document in the same window. Type `LiveVoi` or `LiveVoice v; v.` to see the public class and its method. Type `liveOsc.` for the shared oscillator's members. The editor uses the type from the running VM, while a declaration in the current scope takes precedence. The first shred's ordinary local variable `privateNumber` remains private. To use a shared variable in executable ChucK code, declare it with the same global type and name in each document that accesses it.

The status bar shows the sample rate, VM time in seconds and active shred count. Hover over the VM button to inspect up to twelve shred IDs, names and ages and twelve shared global names and types. Click it to select the Virtual Machine Monitor tab below the editor. The time display follows ChucK time and can differ from wall-clock time.

* Adding or replacing code through miniAudicle refreshes the compiler snapshot. The editor also requests global names and types when the active shred IDs change. Updates arrive asynchronously through the existing VM monitor.
* Ending a shred does not necessarily unload its public classes or globals. **Clear Virtual Machine** resets the user namespace. Stopping the VM discards the runtime snapshot and leaves document and plugin completion available.
* The isolated diagnostic compiler cannot see live declarations. A matching live name can be identified in the diagnostic, but the live VM is the authority for code that relies on other shreds. Runtime completion provides metadata, not current variable values, stack frames or a debugger.
* Class changes made entirely outside the editor, for example by code loaded through `Machine`, may need a subsequent successful editor compilation before they appear. Global snapshots hold up to 512 entries with names and type names shorter than 256 bytes.

## Connecting UGens

In a new document, declare `SinOsc osc; Gain mixer; Event ready;`. Type `osc => ` to see compatible UGen instances such as `mixer`, new UGen declaration types such as `Gain`, and output destinations such as `dac`. The event is excluded. Try `osc =< ` or `osc !=> ` for disconnection candidates. These lists only offer existing instances. The feature also works with the VM stopped.

Suggestions follow declared channel metadata. A source must have output channels and a destination must have input channels. The editor omits the source itself and `adc` as a destination. It does not inspect actual patch cables, validate feedback paths or predict every array and multichannel connection. Normal completion remains available for non-audio assignments.

## Limits

The outline recognizes common brace scopes, parameters, simple declarations, inherited members, indexed arrays, simple call chains and some `auto` declarations such as `new SinOsc @=> auto voice;`. Inference is bounded to 24 nesting levels. It can miss declarations in complex control flow, user-defined operators and conversions involving arrays. For an `auto` declaration, the editor inspects up to 2,048 characters before the declaration. The editor uses declared return types and leaves argument validation to the compiler.

Compiler checks skip buffers over 1 MiB and imports that cannot be handled by the isolated compiler, such as unresolved native modules. A literal `@import` inside a string can also suppress the check. A missing underline does not guarantee a successful build. Code depending on other running shreds may produce a diagnostic in isolation. Use the VM and Console Monitor to verify execution.

## Implementation and tests

* `src/qt/mAVMContext.cpp` collects type information on the host thread. The asynchronous globals callback copies bounded names and types into preallocated storage. The UI consumes completed snapshots and never retains pointers to compiler types.
* `src/qt/mADiagnostics.cpp` maintains the dock, tab reports, navigation and dependency notifications. The editor validates each suggested replacement before applying it.
* `src/qt/mACompletion.cpp` uses ChucK namespaces, function signatures and documentation to build an API index. The editor keeps up to 16 indexes in memory. A 300 ms debounce groups edits. Scans time out after 15 seconds and fall back to built-in types on worker failure.
* `src/qt/mACompletionContext.h` builds an outline from masked source text, preserving offsets for navigation. It tolerates incomplete input. The compiler remains responsible for type checking.
* `src/qt/main.cpp` dispatches the internal `--completion-index` worker before GUI startup. The worker receives a JSON request via standard input. For diagnostics the editor waits 850 ms, removes recognized directives while preserving source line numbers and sends the current source snapshots in dependency order. The worker calls `importCode()` for the dependencies and `compileCode()` for the document without running the resulting code. It rejects any remaining import directive. Checks time out after 10 seconds. New edits invalidate pending checks.
* `test/completion/editor.cpp` exercises QScintilla offscreen with temporary preferences, including inherited definition targets, dependency diagnostics, file changes, cycles, scoped references, rename conflicts, overload groups, cross-file preview cancellation, modified target protection per-tab undo, multi-tab diagnostics, unsaved dependency updates, navigation and suggested corrections. The Linux target requires Qt 6 Test and the normal build dependencies.

Run from the repository root with Qt 6 qmake available.

```sh
cd src
make linux
make -f ../test/completion/Makefile check-workspace
make -f ../test/completion/Makefile check-runtime
make -f ../test/completion/Makefile check-completion
make -f ../test/completion/Makefile check-completion \
  CHUGIN_DIR="$(realpath ../../chuck/build/multimedia-linux/install/chugins)"
```

The runtime test drives an embedded ChucK VM using in-memory audio buffers and an offscreen Qt editor. It requires no sound device. The last command additionally tests AudioIO. For a manual check, run `./miniAudicle` from `src`, try the examples above and confirm the Console Monitor receives no output from the document until you explicitly run it.

### Real-time audio regression test on Linux

From `src`, run `make -f ../test/completion/Makefile check-realtime` after building miniAudicle. This optional target needs Bash, D-Bus (`dbus-run-session`), PipeWire, `pipewire-pulse`, WirePlumber 0.5, `pactl`, GNU `timeout` and a build with PulseAudio support. It needs permission to create local sockets.

The test starts a temporary private audio session with hardware discovery disabled. It checks that the only output is a virtual stereo sink configured for 48 kHz. The host starts with automatic sample rate selection and calculates the VM reply interval from the negotiated rate and buffer size. This avoids dividing by zero when the requested rate is still unset.

The test waits for the audio clock to advance, adds a silent shred, replaces it, clears the VM and stops the host. It checks command replies, running shred count, public types and global variables along the way. The session shuts down on exit. This verifies the real-time callback path without testing physical audio devices or audible output.
