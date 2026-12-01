import cv2,numpy as np
from pathlib import Path
p=next(Path('ARCHIVOS').rglob('Saenz_Arias_Josue_Gabriel_A.png'))
im=cv2.imread(str(p),cv2.IMREAD_UNCHANGED)
print(p, im.shape, im.dtype, 'pixel defensa',im[118,160], 'pixel 1 alterado',im[52,51])
def rough(z):
 z=z.astype(float)
 return round((np.abs(np.diff(z,axis=0)).mean()+np.abs(np.diff(z,axis=1)).mean())/2,3)
for i,c in enumerate(cv2.split(im)):
 h=np.bincount(c.ravel(),minlength=256)
 print('CANAL',i,'min max',c.min(),c.max(),'niveles',np.count_nonzero(h),'0/255',h[0],h[255],'top',sorted(enumerate(h),key=lambda t:-t[1])[:12])
 print('percentiles',np.percentile(c,[0,1,5,50,95,99,100]))
 print('rugosidad raw',rough(c),'mediana',rough(cv2.medianBlur(c,3)))
 for k in range(1,8):
  z=((c.astype(np.uint16)>>k)|(c.astype(np.uint16)<<(8-k))).astype(np.uint8)
  print('ROR',k,rough(z),rough(cv2.medianBlur(z,3)))
import itertools
c0,c1,c2=cv2.split(im)
a=255-c0
m=cv2.medianBlur(a,3)
# corregir solo extremos detectados, conservar resto
a=np.where((c0==0)|(c0==255),m,a).astype(np.uint8)
b=((c1.astype(np.uint16)>>5)|(c1.astype(np.uint16)<<3)).astype(np.uint8)
c=np.rint((c2.astype(float)-92)*255/69).clip(0,255).astype(np.uint8)
print('extremos c2',[(i,int((c2==i).sum())) for i in range(92,98)],[(i,int((c2==i).sum())) for i in range(155,162)])
for i,z in enumerate([a,b,c]):
 print('rest',i,'minmax',z.min(),z.max(),'pixel1',z[52,51],'pixel2',z[118,160],'mediana total',m[52,51],m[118,160])
print('correlaciones',np.corrcoef([z.ravel() for z in [a,b,c]]))
rows=[]
for perm in itertools.permutations(range(3)):
 out=cv2.merge([[a,b,c][i] for i in perm])
 out=cv2.resize(out,(320,240))
 cv2.putText(out,'BGR '+str(perm),(5,22),cv2.FONT_HERSHEY_SIMPLEX,.65,(255,255,255),2)
 rows.append(out)
cv2.imwrite('comparacion_ordenes.png',np.vstack([np.hstack(rows[:3]),np.hstack(rows[3:])]))
