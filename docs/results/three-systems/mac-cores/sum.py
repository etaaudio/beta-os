import glob,re,collections
R=collections.defaultdict(list)
for f in sorted(glob.glob('*-?.log')):
    c=f.rsplit('-',1)[0]; t=open(f,errors='replace').read().replace('\r','')
    for m in re.finditer(r'== (\w+) (\w+)\n(.*?)percore:([^\n]*)',t,re.S):
        b=m[3]; l=re.search(r'time lost (-?[\d.]+) ms, longest wait ([\d.]+)',b)
        R[c,m[2],m[1]].append((bool(re.search(r'^OK',b,re.M)),float(l[1]) if l else None,float(l[2]) if l else None,m[4].strip()))
for k in sorted(R,key=lambda k:(k[1]!='quiet',k[0],k[2])): print(*k,'clean',sum(x[0] for x in R[k]),'/',len(R[k]),' lost',[x[1] for x in R[k]],' longest',[x[2] for x in R[k]],' percore',R[k][0][3],'|',R[k][-1][3])
