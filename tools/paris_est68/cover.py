"""Surface materials for the apron and valleys obscured by roof returns."""
from pathlib import Path
import csv
import json
import sys
import numpy as np
import osmium
import pyproj
import shapely as s
import rasterio.features
from affine import Affine
from scipy import ndimage as ndi

def cover(pbf, treefile, plots, cache):
    project=pyproj.Transformer.from_crs(4326,2154,always_xy=True)
    def local(lon,lat):
        x,y=project.transform(lon,lat)
        return x-647900,6862100-y
    frame=s.box(6144,-2304,8704,2304)
    shape=(4608,2560)
    def burn(items):
        return rasterio.features.rasterize(items,out_shape=shape,transform=Affine.translation(6144,-2304),
                                           fill=0,dtype='uint8')
    fac=osmium.geom.WKBFactory()
    areas=osmium.FileProcessor(pbf).with_locations().with_areas().with_filter(
        osmium.filter.EntityFilter(osmium.osm.AREA)).with_filter(
        osmium.filter.KeyFilter('landuse','natural','leisure','amenity','landcover','surface'))
    land=[]
    for obj in areas:
        t=obj.tags
        if 'building' in t: continue
        if t.get('natural') in ('wood','scrub','tree_row') or t.get('landuse')=='forest':
            kind=3
        elif (t.get('leisure') in ('park','garden','pitch') or t.get('natural') in ('grassland','heath')
              or t.get('landuse') in ('grass','cemetery','meadow','recreation_ground','village_green','allotments')
              or t.get('amenity')=='grave_yard' or t.get('landcover')=='grass'):
            kind=2
        elif t.get('surface') in ('gravel','sand','fine_gravel','compacted'):
            kind=4
        else:continue
        g=s.transform(s.from_wkb(fac.create_multipolygon(obj)),local,interleaved=False)
        if g.intersects(frame):land.append((g,kind))
    ground=burn(sorted(land,key=lambda x:x[1]))
    footprint=[]
    for line in Path(plots).read_text().splitlines():
        p=json.loads(line)
        if p['type']=='water' or p['tags'].get('layer')=='-1': continue
        g=s.from_wkt(p['wkt'])
        footprint.append((g,105+int(p['id']*2654435761 % 67)))
    crowns=[]
    with open(treefile,encoding='utf-8-sig') as f:
        for t in csv.DictReader(f,delimiter=';'):
            if not t['geo_point_2d']:continue
            lat,lon=map(float,t['geo_point_2d'].split(','))
            x,z=local(lon,lat)
            if not (6135<x<8715 and -2315<z<2315): continue
            r=np.clip(float(t['hauteurenm'] or 8)*.29,1.5,5.25)
            crowns.append((s.Point(x,z).buffer(r,quad_segs=5),1))
    print(len(land),len(footprint),len(crowns))
    np.savez(Path(cache)/'cover.npz',ground=ground,roofs=burn(footprint),trees=burn(crowns))

if __name__=='__main__':cover(*sys.argv[1:])
