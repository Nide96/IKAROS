"""OSM surface network in the game metric frame. No private OSM API key or network."""
import json
import sys
import osmium
import pyproj
import shapely as s

TYPES = dict(trunk=9, primary=8, secondary=7, tertiary=6, unclassified=5.1, residential=4.8,
             living_street=4.1, service=3.6, road=4.5, busway=6, motorway=9.6)

def number(tag, default):
    try:
        return float(tag.split(';')[0].replace(' m',''))
    except (ValueError,AttributeError):
        return default

def roads(pbf, dest):
    factory=osmium.geom.WKBFactory()
    project=pyproj.Transformer.from_crs(4326,2154,always_xy=True)
    box=s.box(6112,-2336,8736,2336)
    def local(lon,lat):
        x,y=project.transform(lon,lat)
        return x-647900,6862100-y
    ways=osmium.FileProcessor(pbf).with_locations().with_filter(
        osmium.filter.EntityFilter(osmium.osm.WAY)).with_filter(osmium.filter.KeyFilter('highway'))
    count=0
    with open(dest,'w') as stream:
        for obj in ways:
            t=obj.tags
            typ=t['highway'].removesuffix('_link')
            if typ not in TYPES or t.get('area')=='yes' or t.get('tunnel','no')!='no' or t.get('bridge','no')!='no':
                continue
            if t.get('service') in ('driveway','parking_aisle','drive-through') or len(obj.nodes)<2:
                continue
            pt=obj.nodes[0]
            if not pt.location.valid():continue
            if not (2.35<pt.lon<2.440 and 48.814<pt.lat<48.903):
                continue
            try:
                line=s.from_wkb(factory.create_linestring(obj))
            except (RuntimeError,osmium.InvalidLocationError):
                continue
            g=s.transform(line,local,interleaved=False)
            if not box.intersects(g):
                continue
            lanes=number(t.get('lanes'),0)
            default=lanes*3 if 0<lanes<=6 else TYPES[typ]
            if not lanes and t.get('oneway')=='yes':
                default=min(default,4.2)
            width=number(t.get('width'),default)
            r=max(1.65,min(9,width*.5))
            stream.write(json.dumps([r,s.to_wkt(g,rounding_precision=3)])+'\n')
            count+=1
    print(count,'surface road sections')

if __name__=='__main__':
    roads(*sys.argv[1:])
