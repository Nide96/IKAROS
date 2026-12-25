import gzip
import json
from collections import Counter

import shapely as sh
from paris_lidar import convert
from shapely.geometry import shape

from .city import inputs, target
from .lots import tolocal
from .settings import base


def fitted(code):
    return base / "shapes" / f"{code}.fits.gz"


def fit(code):
    source = json.loads((inputs / (code + ".geojson")).read_bytes())["features"]
    refs = {v["properties"]["key"]: v["geometry"] for v in source}
    with next((target / code / "city").glob("*.city.jsonl")).open() as stream:
        header = json.loads(next(stream))
        assert header["metadata"]["referenceSystem"].endswith("/2154")
        rejected = Counter()
        result = {}
        misses = {}
        for line in stream:
            f = json.loads(line)
            key = f["id"]
            if key not in refs:
                raise ValueError(f"Unexpected key {key}")
            g = tolocal(shape(refs.pop(key)))
            counters = Counter()
            try:
                data = convert(
                    f,
                    header["transform"],
                    g,
                    counters,
                    max_rmse=7.0,
                    edge_tolerance=0.055,
                )
                if data:
                    attr = f["CityObjects"][key]["attributes"]
                    data["error"] = round(float(attr["rf_rmse_lod22"]), 4)
                    data["nodata"] = round(float(attr["rf_nodata_frac"]), 4)
                    data["density"] = round(float(attr["rf_pt_density"]), 3)
                    result[key] = data
                else:
                    misses[key] = next(iter(counters))
                    rejected.update(counters)
            except (
                ValueError,
                TypeError,
                KeyError,
                IndexError,
                sh.GEOSException,
            ) as err:
                rejected[type(err).__name__] += 1
                misses[key] = str(err)[:160]
        assert not refs
    print(code, len(result), len(source), dict(rejected), flush=True)
    (base / "shapes" / f"{code}.rejected.json").write_text(json.dumps(misses))
    dest = fitted(code)
    tmp = dest.with_suffix(".tmp")
    with gzip.GzipFile(tmp, "wb", compresslevel=3, mtime=0) as f:
        f.write(json.dumps(result, separators=(",", ":"), sort_keys=True).encode())
    tmp.replace(dest)
