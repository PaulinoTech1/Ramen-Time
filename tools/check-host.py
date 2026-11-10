"""Run CMake's single-source host test targets using the MSVC environment.

Launch after VsDevCmd.bat. Keep assertions enabled and retain signed crash
exit codes. This avoids the stalled CMake manifest-link probe on this host.
"""
import concurrent.futures
import json
import pathlib
import re
import subprocess
import sys

root = pathlib.Path(__file__).resolve().parent.parent
out = root / 'docs/evidence/merge/host'
out.mkdir(parents=True, exist_ok=True)
build = root / '.tools/h'
build.mkdir(parents=True, exist_ok=True)
cmake = (root / 'CMakeLists.txt').read_text()
targets = dict(re.findall(r'add_executable\((\w+)\s+(tests/[\w/]+\.cpp)\)', cmake))
suites = re.findall(r'add_test\(NAME\s+([\w-]+)\s+COMMAND\s+(\w+)\)', cmake)
if len(sys.argv) > 1:
    selected = set(sys.argv[1:])
    suites = [(s, t) for s, t in suites if s in selected]
    if not suites:
        print('No suites match the selection:', ' '.join(sys.argv[1:]), file=sys.stderr)
        sys.exit(2)
missing = sorted({t for _, t in suites if t not in targets})
if missing:
    print('No CMake target for:', ', '.join(missing), file=sys.stderr)
    sys.exit(2)


def run(suite):
    name, target = suite
    exe = build / (name + '.exe')
    command = ['cl', '/nologo', '/std:c++20', '/EHsc', '/W4', '/WX', '/O2',
               '/I', str(root), str(root / targets[target]),
               '/Fe:' + str(exe), '/Fo:' + str(build / (name + '.obj'))]
    if target in ("stream_tests","gl_state_tests"): command[1:1]=["/I", str(root / "tests/fake")]
    try:
        compile_result = subprocess.run(command, cwd=root, capture_output=True, timeout=120)
        log = compile_result.stdout + compile_result.stderr
        run_code = None
        if compile_result.returncode == 0:
            result = subprocess.run([str(exe)], cwd=root, capture_output=True, timeout=120)
            log += result.stdout + result.stderr
            run_code = result.returncode
        passed = compile_result.returncode == 0 and run_code == 0
        (out / (name + '.log')).write_bytes(log)
        return dict(suite=name, compile=compile_result.returncode, run=run_code, passed=passed)
    except subprocess.TimeoutExpired as error:
        (out / (name + '.log')).write_bytes((error.stdout or b'') + (error.stderr or b''))
        return dict(suite=name, passed=False, error='timeout')


with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
    results = []
    for result in pool.map(run, suites):
        results.append(result)
        print(result['suite'], 'PASS' if result['passed'] else 'FAIL', flush=True)
(out / ('selected.json' if len(sys.argv) > 1 else 'results.json')).write_text(json.dumps(results, indent=2))
print(sum(r['passed'] for r in results), '/', len(results), 'passed')
sys.exit(0 if all(r['passed'] for r in results) else 1)
