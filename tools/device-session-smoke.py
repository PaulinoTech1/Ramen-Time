import subprocess,time,struct
from pathlib import Path
adb=r'C:\Users\PS5Killer\AppData\Local\Android\Sdk\platform-tools\adb.exe'
def run(*args):
 return subprocess.check_output([adb,*args],timeout=15)
def own_focus():
 lines=run('shell','dumpsys','window').decode('utf-8','replace').splitlines()
 return any('mCurrentFocus=' in line and 'com.ramentime.controllers' in line for line in lines)
def tap(x,y):
 if not own_focus(): raise RuntimeError('Arena no longer focused; refusing test taps')
 run('shell','input','tap',str(x),str(y))
def save(name,*args): Path('docs/'+name).write_bytes(run(*args))
image=run('exec-out','screencap','-p')
if struct.unpack('>II',image[16:24])!=(2404,1080): raise RuntimeError('Unexpected display geometry; refusing test taps')
started=time.monotonic()
try:
 tap(880,935)
 time.sleep(1)
 save('session-flight-verified.png','exec-out','screencap','-p')
 save('session-memory-start.txt','shell','dumpsys','meminfo','com.ramentime.controllers')
 save('session-thermal-start.txt','shell','dumpsys','thermalservice')
 for round in range(12):
  tap(880,935)
  time.sleep(15)
  print('Completed active round',round+1,'of 12',flush=True)
  if round==1: save('session-memory-warm.txt','shell','dumpsys','meminfo','com.ramentime.controllers')
 save('session-memory-end.txt','shell','dumpsys','meminfo','com.ramentime.controllers')
 save('session-thermal-end.txt','shell','dumpsys','thermalservice')
finally:
 if own_focus(): tap(1300,935)
 save('session-perf-log.txt','logcat','-d','-s','RamenPerf:I','RamenTime:I','AndroidRuntime:E')
 Path('docs/session-device-duration.txt').write_text(str(time.monotonic()-started))
