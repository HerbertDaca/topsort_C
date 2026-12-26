"""Black-box CLI contract tests, also run against sanitizer instrumentation."""
import pathlib
import subprocess
import sys
import tempfile
import unittest

EXE = str(pathlib.Path(sys.argv.pop(1)).resolve())


class TestCLI(unittest.TestCase):
    def execute(self, count, data):
        with tempfile.TemporaryDirectory() as d:
            path = pathlib.Path(d) / "edges.txt"
            path.write_bytes(data)
            return subprocess.run([EXE, str(count), str(path)], capture_output=True,
                                  text=True, timeout=10)

    def rejected(self, count, data):
        r = self.execute(count, data)
        self.assertEqual(r.returncode, 2, r.stderr)
        self.assertEqual(r.stdout, "")

    def test_graph(self):
        edges = [(0,1),(1,3),(4,2),(2,3),(2,5),(4,5)]
        r = self.execute(6, b"0 1\n1 3\n4 2\n2 3\n2 5\n4 5\n")
        self.assertEqual(r.returncode, 0, r.stderr)
        order = list(map(int, r.stdout.split()))
        self.assertEqual(sorted(order), list(range(6)))
        for u,v in edges:
            self.assertLess(order.index(u), order.index(v))

    def test_original_cycle(self):
        graph = pathlib.Path(__file__).resolve().parents[1] / "graph.txt"
        r = self.execute(6, graph.read_bytes())
        self.assertEqual(r.returncode, 1, r.stderr)
        self.assertIn("cycle", r.stderr)
        self.assertEqual(r.stdout, "")

    def test_zero_vertices(self):
        r = self.execute(0, b"")
        self.assertEqual((r.returncode, r.stdout), (0, "\n"))

    def test_comments_and_no_final_newline(self):
        r = self.execute(3, b"# graph\n\n0 1 # inline\n1 2")
        self.assertEqual((r.returncode, r.stdout), (0, "0 1 2\n"))

    def test_out_of_range(self): self.rejected(3, b"0 3\n")
    def test_negative(self): self.rejected(3, b"-1 2\n")
    def test_huge_integer(self): self.rejected(3, b"0 9999999999999999999999999999999\n")
    def test_trailing_tokens(self): self.rejected(3, b"0 1 2\n")
    def test_incomplete(self): self.rejected(3, b"0\n")
    def test_nonnumeric(self): self.rejected(3, b"X 1\n")
    def test_no_separator(self): self.rejected(3, b"0+1\n")
    def test_nul(self): self.rejected(3, b"0 1\x00extra")
    def test_long_line(self): self.rejected(3, b"0 1" + b" "*4096)
    def test_invalid_vertex_count(self): self.rejected("-1", b"")
    def test_missing_file(self):
        with tempfile.TemporaryDirectory() as d:
            r = subprocess.run([EXE,"3",str(pathlib.Path(d)/"missing")],capture_output=True,timeout=10)
        self.assertEqual(r.returncode,2)
    def test_usage(self):
        r = subprocess.run([EXE],capture_output=True,timeout=10)
        self.assertEqual(r.returncode,2)


if __name__ == "__main__":
    unittest.main(verbosity=2)
