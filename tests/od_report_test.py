import importlib.util
import pathlib
import unittest
spec=importlib.util.spec_from_file_location('od',pathlib.Path(__file__).resolve().parents[1]/'tools/od-report.py')
od=importlib.util.module_from_spec(spec);spec.loader.exec_module(od)
def example(mean=10,p99=12):
    return dict(capture_complete=True,scenes=[5],targets=[[1869,900]],cpu_submission_ms=dict(mean=mean,p99=p99),gpu_span_ms=None,rendering_errors=False)
class Checks(unittest.TestCase):
    def test_global_percentile_retains_stall(self):
        result=od.distribution([1.]*98+[30.,200.]);self.assertEqual(result['p99'],30);self.assertEqual(result['maximum'],200)
    def test_unavailable_gpu_does_not_fail(self):
        result=od.compare(example(),example());self.assertEqual(result['status'],'pass');self.assertIn('GPU span',result['unavailable'])
    def test_regression_fails(self): self.assertEqual(od.compare(example(),example(13))['status'],'fail')
    def test_different_scene_is_not_a_speedup(self):
        candidate=example(1);candidate['scenes']=[2];self.assertEqual(od.compare(example(),candidate)['status'],'incomparable')
    def test_error_cannot_pass(self):
        candidate=example(1);candidate['rendering_errors']=True;self.assertEqual(od.compare(example(),candidate)['status'],'fail')
    def test_nan_cannot_hide_regression(self):
        self.assertEqual(od.compare(example(),example(float('nan')))['status'],'fail')
if __name__=='__main__': unittest.main()
