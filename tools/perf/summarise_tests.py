"""Regression checks for the performance log summarizer."""

import contextlib
import io
from pathlib import Path
import tempfile
import unittest

from summarise import main


class SummaryTests(unittest.TestCase):
    def summarize(self, log, encoding="utf-8"):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "playtest.log"
            path.write_text(log, encoding=encoding)
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                main(path)
            return output.getvalue()

    def test_callback_only_capture_reports_coverage_and_window_extremes(self):
        log = (
            "12-07 I/RamenPerf: n=600 callbackHz=59.98 callback_ms p50=16.7 p95=17.6 p99=19.0 max=20.0 "
            "java_pre_ms unsampled java_post_ms p50=0.1 p95=0.2 max=0.3 "
            "alloc_bytes_per_frame=500 gc_count=0 bossState=1 players=2\n"
            "12-07 I/RamenPerf: n=600 callbackHz=59.50 callback_ms p50=16.8 p95=18.0 p99=20.0 max=55.0 "
            "java_pre_ms unsampled java_post_ms p50=0.1 p95=0.4 max=0.6 "
            "alloc_bytes_per_frame=900 gc_count=2 bossState=2 players=2\n"
            "12-07 I/RamenPerf: n=600 callbackHz=59.90 callback_ms p50=16.7 "
            "alloc_bytes_per_frame=unsampled gc_count=unsampled bossState=1 players=2\n"
        )
        result = self.summarize(log, encoding="utf-16")
        self.assertIn("no RamenFrame windows", result)
        self.assertIn("callback windows=3 | callbackHz min 59.5", result)
        self.assertIn("worst p50 16.8 p95 18.0 p99 20.0 max 55.0", result)
        self.assertIn("java_pre_ms worst p95 unsampled max unsampled", result)
        self.assertIn("alloc_bytes_per_frame mean 700", result)
        self.assertIn("GC sampled windows 2/3 | windows with GC 1 | collections in sampled windows 2", result)

    def test_allocation_without_gc_sample_does_not_imply_zero_collections(self):
        result = self.summarize("I/RamenPerf: n=600 alloc_bytes_per_frame=400 gc_count=unsampled\n")
        self.assertIn("GC sampled windows 0/1 | windows with GC unsampled", result)

    def test_errors_are_reported_without_frame_samples(self):
        result = self.summarize("I RamenGfx: gl_error=0\nI RamenGfx: gl_error=1282\nE AndroidRuntime: FATAL EXCEPTION\n")
        self.assertIn("no RamenPerf windows", result)
        self.assertIn("errors: 2", result)


if __name__ == "__main__":
    unittest.main()
