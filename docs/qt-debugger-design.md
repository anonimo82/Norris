# Source debugging in miniAudicle for Qt

The experimental Linux build supports breakpoints, execution controls, source stepping, call stacks and read-only variable inspection with ChucK revision `df8886d5`. You can select a shred to inspect its stack and follow its next step.

## Try a breakpoint

From `src`, run `make linux-debug` with the usual Linux build tools and GNU patch. Launch `./miniAudicle`. The editor detects the executable `ma-debug` beside it when opening a tab. Rebuild both binaries with this target after changing ChucK. A clean standard `make linux` build omits the worker.

Paste this example into a writable tab.

```chuck
repeat(2) {
    <<< 123 >>>;
    1::second => now;
}
```

1. Click the left margin beside line 2 or place the caret there and press **F9**. A red circle marks the requested breakpoint.
2. Press **F5**. An arrow marks the paused statement before the first print. A gray circle indicates a requested line with no matching instruction.
3. Press **F5** again to continue to the next iteration. Press **Shift+F5** to stop or **F5** to finish. The breakpoint remains in the tab.
4. To try manual pause, stop the session, remove the breakpoint and run `while(true) { 1::second => now; }`. Press **F6**, then **Shift+F5**. Manual pause can occur between statements without a source arrow.

The editor context menu also lists these actions. Controls apply to the focused tab. Changing the program stops its session. Stop before editing breakpoints. Breakpoints apply only to the main document and can trigger more than once on a line containing multiple statements. Only resolved local source dependencies are supported. Native plugins and unresolved imports are rejected.

**Run trusted programs only.** F5 runs a private silent VM with in-memory audio, at CPU speed. It can write files and perform other external actions with your permissions. It does not share the live VM's symbols or audio clock. Program output goes to the worker's inherited standard error stream. A native call can delay pause. Stop requests termination and kills the worker after 500 ms if necessary.

## Step through a call

Pause on a call in the main document and use the following shortcuts in that tab.

| Shortcut | Effect |
| --- | --- |
| F11 | Step Into stops at the next mapped statement, including a called ChucK function. |
| F10 | Step Over waits for a statement at the same or shallower depth. |
| Shift+F11 | Step Out waits for a statement in a caller. At the outermost level execution continues until another breakpoint or completion. |
| Ctrl+Alt+K | Call Stack lists the innermost frame first. Select a frame to visit its source location. |

A breakpoint can interrupt any step. Native functions execute in one step. ChucK time and other shreds may advance during a wait. The debugger follows the paused shred until it exits or another breakpoint takes priority. A manual pause between audio buffers has no selected shred or stack. Use Step Into to reach a mapped statement.

The arrow stays at the execution point when you browse a caller. When execution stops inside an imported function, use Call Stack to visit the imported file. Return to the tab that launched the debug session to continue. Only the most recent 128 frames are shown.

## Inspect variables

Pause at a breakpoint or step to a statement. Press **Ctrl+Alt+V** in the launching editor or choose **Debug Variables** from its context menu. The read-only window shows the name, type, value and scope of each variable. It refreshes when execution stops again and closes when the session ends.

```chuck
global int count;
42 => count;
fun void tick(int n) {
    n++;
    <<< n >>>;
}
tick(41);
```

Set a breakpoint on `n++`. Open the inspector and check that argument `n` is 41 and global `count` is 42. Press **F10** in the editor. Both should now be 42.

Values belong to the innermost active frame at a mapped statement boundary, before the statement executes. Browsing callers does not switch the inspector to their frames. A manual pause between instructions may have no values. An inner declaration hides its outer namesake until its scope ends.

The worker copies compiler metadata before each statement and checks the current stack bounds and allocation identity before reading local storage. It queries registered globals on the paused VM thread. The UI receives formatted values only. It never evaluates expressions or calls user-defined formatting methods.

* The snapshot contains at most 128 locals and arguments and 256 rows overall, including globals.
* Strings show up to 256 UTF-8 bytes. One-dimensional integer and float arrays show up to eight elements.
* Local times and durations use samples. Null local references display `null`. Other objects generally show their type. Object fields, nested arrays and unsupported value types have no detailed preview.

## Follow a shred

Pause the debug VM and press **Ctrl+Alt+J** in the launching editor, or choose **Debug Shreds**. The menu shows the sample clock, shred IDs, names, parent IDs and scheduling states. A check mark identifies the current selection. The paused shred is the one that hit a breakpoint or was executing at a manual pause. A ready shred can run at the current time. Other shreds can be waiting for an event or a future time.

Try this in a fresh document.

```chuck
Event go;
fun void child() {
    go => now;
    1::ms => now;
    int x;
}
spork ~ child();
me.yield();
go.signal();
2::ms => now;
int done;
```

1. Set a breakpoint on `go.signal();` and press **F5**. The parent pauses just before it signals the event.
2. Open **Debug Shreds** and select the child in **Event wait**. Selection keeps the clock frozen. **Ctrl+Alt+K** shows the last known stack. Suspended shreds have no execution arrow or variable snapshot.
3. Press **F11**. The parent signals the event and the child stops at its timed wait. Inspect the menu again to see the parent in **Timed wait**.
4. Press **F10** to advance to the child's declaration. Step again to follow the surviving parent after the child exits.

Pause and Stop affect the entire debug session. Selection controls inspection and stepping. Other shreds can run during a step and their breakpoints take priority. If the selected shred never wakes, use **F6** to pause again or **Shift+F5** to stop.

## What the current VM exposes

Paths below are relative to `src/chuck/src/core`.

| Evidence | Implication |
| --- | --- |
| `chuck_vm.h` declares `CK_MSG_PAUSE`. The message dispatcher in `chuck_vm.cpp` has no corresponding handler. | Sending the message cannot implement pause. |
| `Chuck_VM_Shred::run` calls `instr[pc]->execute` before advancing the program counter. | A debug hook before execution can stop before a statement has side effects. |
| `Chuck_Instr::m_linepos` defaults to zero in `chuck_instr.cpp`. The emitter assigns locations selectively in `chuck_emit.cpp`. | Error locations alone cannot guarantee a breakpoint before each statement. |
| `Chuck_VM_Shred_Status` reports ID, name, start time and event wait state. The VM calls watchers on spork and removal. | Use these for shred identity and lifecycle. They cannot provide line stepping or variable values. |
| `Chuck_Instr_Func_Call` and `Chuck_Instr_Func_Return` in `chuck_instr.cpp` manage execution frames. | Instrument calls and returns and preserve compiler metadata for variable names, types, scope and storage. |

## Execution model

Each editor launches a private QProcess on explicit request. The worker drives ChucK with in-memory buffers and accepts control messages on a separate pipe from program output. Each process owns one execution session. Resume and selection commands include the current stop number. The worker rejects stale commands. Editing the launching document invalidates the snapshot and stops the session.

The VM checks for breakpoints before executing a mapped instruction. Resuming executes that instruction once, so the next loop iteration can stop again. The worker also polls for commands inside busy shreds and between buffers. The Qt parent can kill the child if it fails to respond.

## Milestones and acceptance tests

1. **Worker and source mapping.** Add opt-in statement entry metadata in ChucK and a headless worker in miniAudicle. Map source identity and line to executable instruction offsets. Test blank lines, comments, loops, multiline statements, imported files with identical line numbers and compilation errors. Keep unresolved lines visibly unbound.
2. **Breakpoints and execution controls.** Use QScintilla markers and expose start, pause, continue and stop. Verify a stop precedes a side effect, a loop stops again, and stopping a busy worker leaves the UI and live VM responsive.
3. **Stepping and call stack.** Track per-shred call depth. Test step into, over and out with recursion, native calls, returns and timed waits. Verify stack order and file navigation.
4. **Read-only variable inspection.** Snapshot typed locals, arguments and globals at a stop. Test shadowed names, expired scopes and null references. Bound array previews and avoid invoking user code during inspection.
5. **Multiple shreds and regression coverage.** Test parent and child lifetimes, event waits, time advancement, competing breakpoints, restart and worker crashes. Run editor, in-memory VM and virtual audio tests with debugging disabled.

The instrumentation lives in `src/debug`. The build applies patches only to temporary copies in `qt-build`. Recheck all three patches when updating the ChucK submodule.

## Milestone 1 prototype on Linux

After `make linux` in `src`, run `make -f ../test/completion/Makefile check-debugger`. This target uses GNU patch to generate a private copy of the pinned emitter under `qt-build` and Python 3 for the tests. Only `qt-build/ma-debug` links the instrumented copy. The normal editor and both ChucK checkouts remain untouched. Review the patch against the emitter before changing the pinned revision.

The headless worker reads one JSON request from standard input until EOF and exits after compilation. To try it from `src`, run

```sh
echo '{"command":"map","revision":1,"main":{"id":"main.ck","code":"// example\n1 => int n; n++;"}}' | qt-build/ma-debug
```

The optional `modules` array contains dependency snapshots in compilation order. Each uses the same `id` and `code` fields as `main`. Supply unique source IDs and strip resolved import directives while preserving line breaks. The worker rejects any remaining literal `@import` text, even inside comments or strings. Requests are limited to 4 MiB. The worker disables native plugin loading and the network listener and does not start the audio driver or schedule the program.

Read the JSON after the `MA-DEBUG ` prefix. A successful response echoes the revision and includes one entry per distinct source line and statement entry point. Lines are one-based. The pair of a compilation-local block ID and a zero-based program counter identifies an instruction. One line can have multiple entries. Leave lines with no entry unbound. On compilation failure, discard the entire map and show the error for the identified source. This mode only compiles.

## Milestone 2 execution protocol

With `--run`, send one newline-terminated JSON request with command `run` and an array of one-based `breakpoints` in addition to the snapshot. Keep the input pipe open. The first `running` event lists bound lines. Each `paused` event supplies a stop number, line and shred ID. Zero indicates unavailable location or identity. Send `continue N` with the current stop number, `pause` or `stop` on separate lines. Each process owns one session. Natural completion emits `finished`.

The optional build instruments private copies of both the emitter and interpreter. Only the worker checks the command pipe between audio buffers and periodically during instruction dispatch. To test both the protocol and offscreen Qt controls, run `make -f ../test/completion/Makefile check-debugger check-debug-editor` in `src`.


## Milestone 3 execution protocol

The private interpreter records ChucK function entry and return on a stack for each shred. It removes the stack when the VM discards the shred. A paused event includes the source ID, total depth and an array of frames with function names, source IDs and one-based lines. Send `into N`, `over N` or `out N` using the current stop number. The worker ignores stale commands. The tests cover recursive calls, native functions, timed waits, imported methods, keyboard controls and caller navigation.

## Variable and shred snapshots

Paused events include `variables`, `shreds` and the logical clock in samples (`now`). The command `select ID N` selects a live shred by ID at stop number N. The worker emits a new paused event with a fresh stop number. Switching back to the original paused shred restores its current statement and variable snapshot. Tests cover event waits, time advancement, competing breakpoints, parent and child exit, stale selection commands, worker termination and restart.
