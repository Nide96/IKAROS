"""Half-metre returns for a local reflectance mosaic, with no intermediate LAS."""
from pathlib import Path
import numpy as np
import laspy
import sys
from concurrent.futures import ThreadPoolExecutor
from extract import TILES


def process(tile):
    i,j = tile
    path = Path(sys.argv[1]) / f'LHD_FXX_0{i}_{j}_PTS_LAMB93_IGN69.copc.laz'
    dest = Path(sys.argv[2]) / f'signal-{i}-{j}.npy'
    if dest.exists():
        return
    sel = laspy.DecompressionSelection.base().decompress_intensity().decompress_classification()
    accum = np.zeros(4000000, np.uint32)
    count = np.zeros(4000000, np.uint16)
    with laspy.open(path, decompression_selection=sel, laz_backend=laspy.LazBackend.Lazrs) as f:
        assert np.allclose(f.header.scales,.01) and not np.any(f.header.offsets)
        for pts in f.chunk_iterator(1000000):
            ix = (np.asarray(pts.X)-i*100000)//50
            iz = (j*100000-np.asarray(pts.Y))//50
            valid = (ix>=0)&(iz>=0)&(ix<2000)&(iz<2000)
            loc = (iz[valid]*2000+ix[valid])
            np.add.at(accum,loc,np.minimum(np.asarray(pts.intensity)[valid],5000))
            np.add.at(count,loc,1)
    result = (accum//np.maximum(count,1)).reshape(2000,2000).astype('<u2')
    np.save(dest,result)
    print(i,j,np.count_nonzero(result),np.percentile(result,[10,50,90]))


if __name__ == '__main__':
    with ThreadPoolExecutor(max_workers=3) as pool:
        list(pool.map(process,TILES))
