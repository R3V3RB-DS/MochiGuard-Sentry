# Unpacks clips for a look: view.py OUT.png scale background clip:coat:picture ...
import sys,struct,numpy as np
from PIL import Image
OPAQUE=lambda p:'bg_' in p or 'sp_' in p
def load(p):
    b=open(p,'rb').read();x,y,w,h,n,r,k,l=struct.unpack('<8i',b[:32]);pal=np.frombuffer(b,'>u2',242*k,32).reshape(k,242);d=b[32+484*k:];assert len(d)==l
    fr=[];at=0
    for i in range(n):
        L=d[at]|d[at+1]<<8|d[at+2]<<16;at+=3;e=at+L;at+=2+2*((h+15)//16);im=np.zeros((h,w),np.uint8)
        for yy in range(h):
            if yy%16==0:ab=np.full(w,0 if OPAQUE(p) else 255,np.uint8)
            c=d[at];at+=1
            if c!=255:at+=1
            q=0;row=ab.copy()
            while q<w:
                o=d[at];at+=1
                if o==0x3F:q=w
                elif o<0x40:q+=o+1
                elif o<0x80:m=o-0x3F;row[q:q+m]=np.frombuffer(d[at:at+m],np.uint8);at+=m;q+=m
                else:m=o-0x80+2;row[q:q+m]=d[at];at+=1;q+=m
            im[yy]=row;ab=row
        assert at==e;fr.append(im)
    return x,y,pal,fr,r
def rgb(p):p=p.astype(int);return np.stack([(p>>11)*255//31,(p>>5&63)*255//63,(p&31)*255//31],-1)
def over(bg,c,coat,i,dx=0,dy=0):
    x,y,pal,fr,_=c;im=fr[i%len(fr)];h,w=im.shape;P=rgb(pal[coat]);x+=dx;y+=dy
    X0,Y0=max(0,x),max(0,y);X1,Y1=min(240,x+w),min(252,y+h);im=im[Y0-y:Y1-y,X0-x:X1-x];s=bg[Y0:Y1,X0:X1].astype(float)
    a=np.zeros(im.shape);a[im<=240]=8;m=(im>=241)&(im<=247);a[m]=im[m]-240;k=(im>=248)&(im<=254);a[k]=im[k]-247
    col=np.where((im<=240)[...,None],P[np.minimum(im,240)],np.where(m[...,None],P[241],np.array([43,23,48])))
    bg[Y0:Y1,X0:X1]=(s*(8-a[...,None])+col*a[...,None])/8
if __name__=='__main__':
    out,sc,bg=sys.argv[1],int(sys.argv[2]),sys.argv[3];t=[]
    for a in sys.argv[4:]:
        p,c,i=a.split(':');q=np.zeros((252,240,3),np.uint8);q[:]=[int(bg[j:j+2],16) for j in(0,2,4)];over(q,load(p),int(c),int(i));t.append(q)
    n=len(t);cols=min(6,n);t+=[np.zeros_like(t[0])]*(-n%cols);im=np.concatenate([np.concatenate(t[i:i+cols],1) for i in range(0,len(t),cols)],0)
    Image.fromarray(im).resize((im.shape[1]*sc,im.shape[0]*sc),0).save(out)
