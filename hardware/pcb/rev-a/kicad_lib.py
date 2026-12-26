import re,os
SY="/Applications/KiCad/KiCad.app/Contents/SharedSupport/symbols/"
_c={}
def raw(lib,name):
    if lib not in _c: _c[lib]=open(SY+lib+".kicad_sym").read()
    s=_c[lib]; i=s.index('\t(symbol "%s"\n'%name); d=0
    for j in range(i,len(s)):
        if s[j]=='(' : d+=1
        elif s[j]==')':
            d-=1
            if d==0: return s[i:j+1]
def sym(lib,name):
    b=raw(lib,name); m=re.search(r'\(extends "([^"]+)"\)',b)
    if m:
        p=m[1]; b=raw(lib,p).replace('"%s"'%p,'"%s"'%name,1).replace('(symbol "%s_'%p,'(symbol "%s_'%name)
    return b
def pins(b):
    out={}
    for m in re.finditer(r'\(pin (\w+) \w+\s*\(at ([-\d.]+) ([-\d.]+) (\d+)\)(.*?)\(number "([^"]+)"',b,re.S):
        n=re.search(r'\(name "([^"]*)"',m[5]); out[m[6]]=(float(m[2]),float(m[3]),n[1],m[1])
    return out
