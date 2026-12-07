import pathlib,re,json,statistics as st,sys
p=pathlib.Path(sys.argv[1])
for file in sorted(p.glob("*-frames.log")):
 t=file.read_text(errors="replace")
 perf=[float(v) for v in re.findall(r"callbackHz=(\d+\.\d+).*players=12",t)]
 j=lambda tag:[json.loads(v) for v in re.findall(r"I/"+tag+r"\(\s*\d+\): (\{.*\})",t)][1:]
 f=[w for w in j("RamenFrame") if w["players"]==12]
 g=j("RamenGpu")
 prefix=file.name.removesuffix("-frames.log")
 print(prefix,"callback Hz (all)",perf)
 if f:
  print("CPU",len(f),sum(w["samples"] for w in f),"scene mean,p95worst,p99worst,max",st.mean(w["scene_cpu_ms"]["mean"] for w in f),*[max(w["scene_cpu_ms"][k] for w in f) for k in ["p95","p99","max"]],"sim",st.mean(w["sim_ms"]["mean"] for w in f),"submit",st.mean(w["cpu_mean_ms"] for w in f),"mode/resolution",sorted({(w["mode"],w["width"],w["height"]) for w in f}))
 if g:
  present=[w["present_interval_ms"] for w in g if w["present_interval_ms"]["n"]>0]
  print("GPU",len(g),sum(w["resolved"] for w in g),sum(w["unresolved"] for w in g),st.mean(w["busy_ms"]["mean"] for w in g),*[max(w["busy_ms"][k] for w in g) for k in ["p95","p99","max"]])
  if present: print("present",sum(w["n"] for w in present),st.median(w["p50"] for w in present),*[max(w[k] for w in present) for k in ["p95","p99","max"]],sum(w["over_1_5_vsync"] for w in present))
 scans=sorted(p.glob(prefix+"-*-thermal.txt"))
 for x in scans:
  th=x.read_text()
  current=th.split("Current temperatures from HAL:")[-1].split("Current cooling devices from HAL:")[0]
  vals={n:round(float(v),1) for v,n in re.findall(r"mValue=([0-9.]+), mType=-?\d+, mName=([^,}]+), mStatus=",current) if n in ["BIG","BIG_MID","LITTLE","MID","battery","VIRTUAL-SKIN","soc_therm"] or "gpu" in n.lower()}
  print(x.name,re.search(r"Thermal Status: (\d+)",th)[1],vals)
 cpu=sorted(p.glob(prefix+"-*-cpu.txt")); app=sorted(p.glob(prefix+"-*-appcpu.txt"))
 def stat(l):
  v=list(map(int,l.read_text().splitlines()[0].split()[1:9]))
  return sum(v),sum(v)-v[3]-v[4]
 def appstat(l):
  v=l.read_text().split(") ",1)[1].split()
  return int(v[11])+int(v[12])
 if len(cpu)>1:
  a,b=stat(cpu[0]),stat(cpu[-1]); print("device CPU percent",100*(b[1]-a[1])/(b[0]-a[0]))
 if len(app)>1:
  dt=app[-1].stat().st_mtime-app[0].stat().st_mtime
  if dt>0: print("app CPU as percent of one core",(appstat(app[-1])-appstat(app[0]))/dt,"sample span",dt)

