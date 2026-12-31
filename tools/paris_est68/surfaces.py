"""Pack only the 84 extra rolling atlas cells. Keep all earlier IKR2/IKJ2 bytes."""
from itertools import pairwise
from pathlib import Path
import json
from io import BytesIO
import struct
import sys
import zlib

import numpy as np
from PIL import Image
import shapely as s
from scipy import ndimage as ndi

W,H = 2560,4608
X,Z = 6144,-2304
CELLS=[(x,z) for z in range(18) for x in range(10) if not (x<8 and 5<=z<17)]


def write(dest, magic, pieces):
    assert len(pieces)==len(CELLS)==84 and all(pieces)
    dest.write_bytes(magic+struct.pack('<84I',*map(len,pieces))+b''.join(pieces))


def raster(cache, terrain):
    roof=np.zeros((H,W),bool)
    green=np.zeros_like(roof)
    signal=np.zeros((H*2,W*2),np.uint16)
    for path in sorted(terrain.glob('points-*.npz')):
        _,i,j=path.stem.split('-')
        col=int(i)*1000-647900-X
        row=6862100-int(j)*1000-Z
        left,right=max(0,col),min(col+1000,W)
        top,bottom=max(0,row),min(row+1000,H)
        if right<=left or bottom<=top:continue
        src=np.s_[top-row:bottom-row,left-col:right-col]
        dst=np.s_[top:bottom,left:right]
        with np.load(path) as a:
            roof[dst]=a['roof'][src]>0
            green[dst]=a['plants'][src]>0
        data=np.load(cache/f'signal-{i}-{j}.npy',mmap_mode='r')
        signal[2*top:2*bottom,2*left:2*right]=data[2*(top-row):2*(bottom-row),2*(left-col):2*(right-col)]
    return roof,green,signal


def network(cache,roof,green):
    # Signed road-edge distances, normals and dash fade use the same metre grid as IKR2.
    field=np.zeros((H,W,4),np.uint8)
    for row in (cache/'roads.jsonl').read_text().splitlines():
        r,wkt=json.loads(row)
        a=s.get_coordinates(s.from_wkt(wkt))-[X+.5,Z+.5]
        for start,end in pairwise(a):
            x,z=np.maximum(0,(np.minimum(start,end)-r-4).astype(int))
            xx,zz=np.minimum([W,H],(np.maximum(start,end)+r+5).astype(int))
            if xx<=x or zz<=z:continue
            u,v=end-start
            d=u*u+v*v
            if d<.09:continue
            j,i=np.ogrid[z:zz,x:xx]
            dx,dz=i-start[0],j-start[1]
            t=np.clip((dx*u+dz*v)/d,0,1)
            px,pz=dx-u*t,dz-v*t
            mask=field[z:zz,x:xx]
            value=np.clip(64+16*(r-np.hypot(px,pz)),0,255)
            take=value>mask[:,:,0]
            mask[:,:,0][take]=value[take]
            mask[:,:,1][take]=np.clip(128+16*px[take],0,255)
            mask[:,:,2][take]=np.clip(128+16*pz[take],0,255)
            mask[:,:,3][take]=np.clip(255*np.minimum(t,1-t)[take]*np.sqrt(d)/3,0,255)
    border=field[:,:,0]<43
    field[:,:,1][border]=ndi.gaussian_filter(roof.astype('f'),1.8)[border]*220
    field[:,:,2][border]=ndi.gaussian_filter(green.astype('f'),1.5)[border]*190
    field[:,:,1:3]&=252
    field[:,:,3]&=248
    return field


def synthetic(signal,plants,buildings,field,rng,ground,cover):
    # An intensity map is not a colour photo. Retain the measured local contrast
    # and paint ground, crown and roof classes with different albedos.
    smooth=lambda a,r: ndi.gaussian_filter(a.astype('f'),r)
    up=lambda a:ndi.zoom(a,2,order=1,grid_mode=True,mode='nearest')
    road=up(np.clip((field[:,:,0].astype('f')-40)/40,0,1))
    trees=up(smooth(plants,.8))
    roofs=up(smooth(buildings,.65))
    ok=signal>0
    data=np.log(np.maximum(signal,60).astype('f')/800.)
    fill=smooth(data*ok,1.3)/np.maximum(.001,smooth(ok,1.3))
    data=np.where(ok,data,fill)
    broad=smooth(data,3.8)
    small=rng.standard_normal(data.shape,dtype=np.float32)
    detail=15*np.clip(data-broad,-2,2)+18*broad+4*small
    detail*=1-.42*road
    tree=trees*(1-road*.85)
    lawn=up(smooth((ground==2)|(ground==3),.78))*(1-road)
    grit=up(smooth(ground==4,1.1))
    # Fill the far visual margin from OSM parcels rather than repeating an
    # orthophoto. Diffuse ambient occlusion follows walls and tree crowns.
    edge=np.clip(smooth(roofs,5)-roofs,0,1)
    shade=smooth(trees,2)*.29+edge*.65
    variation=up(np.where(cover>0,cover.astype('f')-135,0))
    grain=ndi.gaussian_filter(small,2.7)*29
    detail+=grain+3.3*small
    detail+=roofs*(variation+14)-shade*68
    detail+=np.where(ok,0,ndi.gaussian_filter(small,9)*200)
    detail+=12*grit
    c=np.empty((*data.shape,3),np.uint8)
    for k,(base,asphalt,leaf,roof) in enumerate([(136,91,77,142),(133,94,93,142),(128,99,59,145)]):
        paving=(1-lawn)*base+lawn*(99,113,74)[k]
        col=(1-roofs)*paving+roof*roofs
        col=(1-road)*col+road*asphalt
        col=(1-tree)*col+tree*leaf
        c[:,:,k]=np.clip(col+detail,25,224)
    return c


def pack(cache,terrain,orthos,out):
    roof,green,signal=raster(cache,terrain)
    with np.load(cache/'cover.npz') as data:
        cover,trees,ground=(data[key] for key in ('roofs','trees','ground'))
    # Urban inventories also cover streets in strips beyond the laser return grid.
    roof |= cover>0
    green |= trees>0
    field=network(cache,roof,green)
    roads=[zlib.compress(field[j*256:j*256+256,i*256:i*256+256].tobytes(),7) for i,j in CELLS]
    write(out/'belleville.iks',b'IKR3',roads)
    print('Road samples',sum(np.sum(np.frombuffer(zlib.decompress(b),np.uint8)[::4]>64) for b in roads))
    albedo=np.empty((H*2,W*2,3),'u1')
    rng=np.random.default_rng(68060)
    # North and southern scenery apron are synthesized in continuous strips,
    # never independently per streaming tile.
    for a,b in [(0,1280),(4352,4608)]:
        albedo[a*2:b*2]=synthetic(signal[a*2:b*2],green[a:b],roof[a:b],field[a:b],rng,ground[a:b],cover[a:b])
    for j in range(3):
        for i in range(3):
            with Image.open(orthos/f'rgb-{8+i}-{j+1}') as src:
                assert src.size==(2048,2048)
                w=min(2048,2*W-2048*i)
                a=2560+2048*j
                albedo[a:a+2048,2048*i:2048*i+w]=np.asarray(src)[:,:w,:3]
    averaged=albedo.reshape(H,2,W,2,3).sum(axis=(1,3),dtype=np.uint16)//4
    Image.fromarray(averaged.astype('u1')).save(cache/'albedo.png',compress_level=1)
    tiles=[]
    for i,j in CELLS:
        q=albedo[j*512:j*512+512,i*512:i*512+512]
        assert q.max()-q.min()>24
        z=BytesIO()
        Image.fromarray(q).save(z,'JPEG',quality=88)
        tiles.append(z.getvalue())
    write(out/'belleville.ikt',b'IKJ3',tiles)
    print('Texture cells',len(tiles),'max bytes',max(map(len,tiles)))


if __name__=='__main__':
    pack(*map(Path,sys.argv[1:]))
