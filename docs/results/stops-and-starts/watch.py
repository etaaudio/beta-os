# watch.py <label> <seconds>: ETA's log with times, its counters, the Pi's answers to ping, and how late this Mac wakes this program up
import sys,time,json,subprocess,threading,re,os
label,sec=sys.argv[1],float(sys.argv[2]); out=open(label+".txt","w",buffering=1); t0=time.time()
def say(*a): out.write(f"{time.time():.3f} "+" ".join(map(str,a))+"\n")
stop=False; worst=[0.0]; late=[0]; replies=[]
def wake():
    while not stop:
        a=time.monotonic(); time.sleep(.01); d=time.monotonic()-a-.01; worst[0]=max(worst[0],d)
        if d>.1: late[0]+=1; say("MAC LATE",round(d*1000),"ms")
def log():
    p=subprocess.Popen(["tail","-n","0","-F","/Library/Logs/ETA/etad.log"],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True); procs.append(p)
    for l in p.stdout: say("LOG",l.strip())
def ping():
    i=status().get("interface"); a=subprocess.run(["ping6","-c","2","-I",i,"ff02::1"],capture_output=True,text=True).stdout
    mac=status()["peer"].split(":"); want="".join(f"{int(x,16):02x}" for x in mac[3:])
    ad=[x for x in re.findall(r"from (fe80::[^,\s]+)",a) if x.split("%")[0].replace(":","").endswith(want)]
    if not ad: say("NO PING ADDRESS"); return
    p=subprocess.Popen(["ping6","-i","0.2",ad[0]],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True); procs.append(p); last=None
    for l in p.stdout:
        m=re.search(r"icmp_seq=(\d+).*time=([\d.]+)",l)
        if m:
            n,ms=int(m[1]),float(m[2]); replies.append(ms); now=time.time()
            if last and (now-last>.45): say("PING HOLE",round((now-last)*1000),"ms")
            if ms>50: say("PING SLOW",ms)
            last=now
def status():
    try: return json.loads(subprocess.run(["eta","status"],capture_output=True,text=True,timeout=5).stdout)
    except Exception as e: return {}
procs=[]
for f in (wake,log,ping): threading.Thread(target=f,daemon=True).start()
keys="state rate gaps underruns late_cycles late_io dropped generation".split()
while time.time()-t0<sec:
    s=status(); busy=subprocess.run(["pgrep","-f","tests/mac.sh|mac-updates.sh"],capture_output=True).returncode==0
    say("S",{k:s.get(k) for k in keys},"load",round(os.getloadavg()[0],1),"job" if busy else "-"); time.sleep(2)
stop=True
for p in procs: p.kill()
replies.sort(); t=open(label+".txt").read()
print(label,"| lost:",t.count("no STATUS"),"| Mac late >100 ms:",late[0],"worst",round(worst[0]*1000),"ms | ping:",len(replies),"answers, worst",replies[-1:] ,"ms, holes",t.count("PING HOLE"))
