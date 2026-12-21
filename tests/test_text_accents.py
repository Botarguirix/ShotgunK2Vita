"""Accented letters in the pixel font: A has nothing above it, the acute A has one mark, inverted ? is drawn."""
import subprocess,sys,tempfile,os
probe,root=sys.argv[1],sys.argv[2]
lua=r"cls(1) font('pico') print('A',10,20,7) print('\195\129',30,20,7) print('?',50,20,7) print('\194\191',70,20,7) print('\195\145',90,20,7)"
with tempfile.TemporaryDirectory() as t:
    out=os.path.join(t,'a.ppm')
    r=subprocess.run([probe,root,out,lua],capture_output=True,text=True)
    assert r.returncode==0,r.stderr
    d=open(out,'rb').read()
    head,rest=d.split(b'255\n',1)
    def px(x,y):
        i=(y*320+x)*3;return tuple(rest[i:i+3])
    bg=px(0,0)
    def count(x0,x1,y0,y1):return sum(1 for y in range(y0,y1) for x in range(x0,x1) if px(x,y)!=bg)
    assert count(6,28,19,20)==0,'plain A has a mark'
    assert count(28,50,19,20)==1,'acute A needs exactly one mark pixel'
    assert count(88,110,19,20)>=2,'tilde N needs a mark'
    # inverted ? is the vertical mirror of ?
    q=[[px(x,y)!=bg for x in range(48,56)] for y in range(20,25)]
    iq=[[px(x,y)!=bg for x in range(68,76)] for y in range(20,25)]
    assert any(any(r) for r in q) and q[::-1]==iq,'inverted ? must mirror ?'
print('ok accents')
