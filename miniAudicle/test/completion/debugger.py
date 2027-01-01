# SPDX-License-Identifier: GPL-2.0-or-later
"""Black-box checks for source mapping and debug execution."""
import json
import subprocess
import select
import sys
import unittest


def request(code, modules=()):
    payload = {"command": "map", "revision": 42, "modules": modules,
               "main": {"id": "main.ck", "code": code}}
    proc = subprocess.run([sys.argv[1]], input=json.dumps(payload), text=True,
                          capture_output=True, timeout=10, check=True)
    prefix = "MA-DEBUG "
    if not proc.stdout.startswith(prefix):
        raise AssertionError((proc.stdout, proc.stderr))
    return json.loads(proc.stdout[len(prefix):])


class DebuggerMap(unittest.TestCase):
    def test_locations(self):
        module = {"id": "Foo.ck", "code":
                  "public class Foo {\nfun void go() {\n<<<1>>>;\n}\n}"}
        result = request("// comment\n\n1 +\n 2 => int n;\nwhile(n) {\n n--;\n}\nFoo f; f.go();",
                         [module])
        self.assertEqual(result["revision"], 42)
        entries = result["entries"]
        main = [e for e in entries if e["source"] == "main.ck"]
        method = [e for e in entries if e["source"] == "Foo.ck"]
        self.assertEqual([e["line"] for e in main], [3, 5, 6, 8, 8])
        self.assertEqual([e["line"] for e in method], [3])
        self.assertNotEqual(main[0]["block"], method[0]["block"])
        self.assertEqual(main[0]["pc"], 0)
        self.assertLess(main[-2]["pc"], main[-1]["pc"])

    def test_no_execution(self):
        self.assertEqual(request("// empty")["entries"], [])
        self.assertTrue(request("while(true) { 1::second => now; }")["entries"])

    def test_failure_is_atomic(self):
        result = request("Unknown item;", [{"id": "A.ck", "code": "public class A {}"}])
        self.assertEqual(result["source"], "main.ck")
        self.assertIn("Unknown", result["error"])
        self.assertNotIn("entries", result)
        bad = request("int x;", [{"id": "A.ck", "code": "public class A {"}])
        self.assertEqual(bad["source"], "A.ck")
        self.assertTrue(bad["error"])

    def test_input_guards(self):
        self.assertIn("error", request('@import "unknown.chug"'))
        self.assertIn("error", request("", [{"id": "main.ck", "code": ""}]))


class Execution(unittest.TestCase):
    def launch(self, code, points, modules=()):
        self.proc = subprocess.Popen([sys.argv[1], "--run"], stdin=subprocess.PIPE,
                                     stdout=subprocess.PIPE, stderr=subprocess.PIPE, bufsize=0)
        self.addCleanup(self.cleanup)
        self.send(json.dumps({"command": "run", "main": {"id": "test.ck", "code": code},
                              "breakpoints": points, "modules": modules}))
        return self.event("running")

    def cleanup(self):
        if self.proc.poll() is None:
            self.proc.kill()
        self.proc.communicate(timeout=3)

    def send(self, command):
        self.proc.stdin.write((command + "\n").encode())

    def event(self, expected):
        self.assertTrue(select.select([self.proc.stdout], [], [], 4)[0], expected)
        line = self.proc.stdout.readline()
        self.assertTrue(line.startswith(b"MA-DEBUG "), line)
        event = json.loads(line[9:])
        self.assertEqual(event.get("event"), expected, event)
        return event

    def step(self, mode, previous):
        self.send(f"{mode} {previous['stop']}")
        self.event("running")
        return self.event("paused")

    def test_recursion(self):
        self.launch("fun void f(int n){\nif(n>0) {\nf(n-1);\n}\n1::ms => now;\n}\nf(1);\nint x;", [7])
        hit = self.event("paused")
        for mode, lines in [("into", [2, 7]), ("over", [3, 7]), ("into", [2, 3, 7]),
                            ("out", [5, 7]), ("out", [8])]:
            hit = self.step(mode, hit)
            self.assertEqual([frame["line"] for frame in hit["frames"]], lines)
            self.assertEqual(hit["depth"], len(lines))
            self.assertEqual(hit["line"], lines[0])

    def test_over_native_and_timed_call(self):
        self.launch("fun void waitHere(){\n1::ms => now;\n}\nwaitHere();\nMath.sin(1.0);\nint x;", [4])
        first = self.step("over", self.event("paused"))
        self.assertEqual(first["line"], 5)
        last = self.step("into", first)
        self.assertEqual((last["line"], last["depth"]), (6, 1))

    def test_imported_call(self):
        module = {"id": "Foo.ck", "code": "public class Foo {\nfun void go() {\n1::ms => now;\n}\n}"}
        self.launch("Foo f;\nf.go();\nint x;", [2], [module])
        inner = self.step("into", self.event("paused"))
        self.assertEqual(inner["source"], "Foo.ck")
        self.assertEqual([f["source"] for f in inner["frames"]], ["Foo.ck", "test.ck"])
        outer = self.step("out", inner)
        self.assertEqual((outer["source"], outer["line"]), ("test.ck", 3))

    def test_variables(self):
        self.launch('global int count; 42 => count;\n-8 => int x;\n'
                    '[1,2,3,4,5,6,7,8,9] @=> int a[];\n"test" => string label;\n'
                    'SinOsc @ osc;\nfun void foo(int k, float b) {\n'
                    '33 => int y;\n<<<k>>>;\n}\nfoo(x,1.25);', [10, 8])
        outer = self.event("paused")
        values = {v["name"]: v["value"] for v in outer["variables"]}
        self.assertEqual(values["x"], "-8")
        self.assertEqual(values["a"], "[1, 2, 3, 4, 5, 6, 7, 8, …]")
        self.assertEqual(values["label"], '"test"')
        self.assertEqual(values["osc"], "null")
        self.assertEqual(values["count"], "42")
        inner = self.step("continue", outer)
        values = {v["name"]: (v["scope"], v["type"], v["value"]) for v in inner["variables"]}
        self.assertEqual(values, {"count": ("Global", "int", "42"),
                                  "k": ("Argument", "int", "-8"),
                                  "b": ("Argument", "float", "1.25"),
                                  "y": ("Local", "int", "33")})

    def test_scope_and_slot_reuse(self):
        self.launch('1 => int x;\n{\n2 => int x;\n3 => int tmp;\nx++;\n}\n'
                    '{\n[1.25,2.5] @=> float list[];\nx++;\n}\nx++;', [3, 5, 9, 11])
        for expected in [{"x": "1"}, {"x": "2", "tmp": "3"},
                         {"x": "1", "list": "[1.25, 2.5]"}, {"x": "2"}]:
            hit = self.event("paused")
            self.assertEqual(len(hit["variables"]), len(expected))
            self.assertEqual({v["name"]: v["value"] for v in hit["variables"]}, expected)
            self.send("continue " + str(hit["stop"]))
            self.event("running")

    program = ("Event go;\nfun void child(){\ngo => now;\n1::ms => now;\nint x;\n}\n"
               "spork ~ child();\nme.yield();\ngo.signal();\n2::ms => now;\nint done;")

    def test_follow_waiting_child(self):
        self.launch(self.program, [9])
        parent = self.event("paused")
        self.assertEqual(len(parent["shreds"]), 2)
        child = next(s for s in parent["shreds"] if s["state"] == "Event wait")
        self.assertEqual(child["parent"], parent["shred"])
        for invalid in ("select 999999 1", "select 2 0"):
            self.send(invalid)
            self.assertFalse(select.select([self.proc.stdout], [], [], 0.05)[0])
        self.send(f"select {child['id']} {parent['stop']}")
        focus = self.event("paused")
        self.assertEqual(focus["now"], parent["now"])
        self.assertEqual(focus["shred"], child["id"])
        self.assertEqual(focus["frames"][0]["line"], 3)
        self.assertEqual(focus["variables"], [])
        active = self.step("into", focus)
        self.assertEqual((active["line"], active["shred"]), (4, child["id"]))
        self.assertIn("Timed wait", [s["state"] for s in active["shreds"]])
        after = self.step("over", active)
        self.assertEqual(after["line"], 5)
        self.assertGreater(after["now"], active["now"])
        last = self.step("into", after)
        self.assertEqual((last["line"], last["shred"]), (11, parent["shred"]))
        self.assertEqual(len(last["shreds"]), 1)

    def test_other_shred_breakpoint(self):
        self.launch(self.program, [4, 10])
        parent = self.event("paused")
        self.assertEqual(parent["line"], 10)
        child = self.step("over", parent)
        self.assertNotEqual(child["shred"], parent["shred"])
        self.assertEqual(child["line"], 4)

    def test_parent_exit_removes_waiting_child(self):
        self.launch(self.program.split("go.signal()")[0], [8])
        hit = self.event("paused")
        self.assertEqual(len(hit["shreds"]), 2)
        self.send("continue " + str(hit["stop"]))
        self.event("running")
        self.event("finished")
        self.assertEqual(self.proc.wait(timeout=3), 0)

    def test_repeat(self):
        start = self.launch("// skipped\nrepeat(2){\n<<<123>>>;\n}", [1, 3])
        self.assertEqual(start["bound"], [3])
        for n in (1, 2):
            event = self.event("paused")
            self.assertEqual((event["line"], event["stop"]), (3, n))
            if n == 1:
                self.assertFalse(select.select([self.proc.stderr], [], [], 0.1)[0])
            self.send("continue " + str(n-1))
            self.assertFalse(select.select([self.proc.stdout], [], [], 0.1)[0])
            self.send("continue " + str(n))
            self.event("running")
        self.event("finished")
        self.assertEqual(self.proc.wait(timeout=3), 0)
        self.assertEqual(self.proc.stderr.read().count(b"123"), 2)

    def test_pause_busy_loop(self):
        self.launch("while(true) { 1 => int n; }", [])
        self.send("pause")
        self.event("paused")
        self.send("continue 1")
        self.event("running")
        self.send("stop")
        self.assertEqual(self.proc.wait(timeout=3), 0)

    def test_stop_while_paused(self):
        self.launch("while(true) { 1::second => now; }", [1])
        self.event("paused")
        self.send("stop")
        self.assertEqual(self.proc.wait(timeout=3), 0)


if __name__ == "__main__":
    unittest.main(argv=sys.argv[:1])
