import importlib.util
import pathlib
import unittest

spec = importlib.util.spec_from_file_location('report', pathlib.Path(__file__).resolve().parents[1] / 'tools/hw-report.py')
report = importlib.util.module_from_spec(spec)
spec.loader.exec_module(report)

class HardwareReportChecks(unittest.TestCase):
    def test_support_is_not_execution(self):
        self.assertEqual(report.classification(True), report.ADVERTISED)
        self.assertEqual(report.classification(True, True), report.VERIFIED)
        self.assertEqual(report.classification(None, True), report.UNKNOWN)
        self.assertEqual(report.classification(False, True), report.UNSUPPORTED)

    def test_percentiles_include_stall(self):
        s = report.stats([16.] * 98 + [33., 100.])
        self.assertEqual(s['p99_ms'], 33.)
        self.assertEqual(s['max_ms'], 100.)
        with self.assertRaises(ValueError): report.stats([float('nan')])
        with self.assertRaises(ValueError): report.stats([])

    def test_presentation_rejects_duplicate_ids(self):
        with self.assertRaises(ValueError): report.presentation([{'id': 1, 'actual_ns': 100}, {'id': 1, 'actual_ns': 200}])

    def test_missing_ids_not_misreported_as_intervals(self):
        r = report.presentation([{'id': 1, 'actual_ns': 10_000_000}, {'id': 2, 'actual_ns': 20_000_000}, {'id': 4, 'actual_ns': 40_000_000}, {'id': 5, 'actual_ns': 50_000_000}])
        self.assertEqual(r['samples'], 2)
        self.assertEqual(r['missing_id_gaps'], 1)
        self.assertEqual(r['median_ms'], 10.)

    def test_failed_probe_cannot_be_published_as_success(self):
        with self.assertRaises(ValueError): report.build_config({'vulkan': {'error': 'failed'}}, {})

if __name__ == '__main__': unittest.main()
