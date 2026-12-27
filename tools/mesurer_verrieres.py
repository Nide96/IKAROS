"""Full-screen flight benchmarks. The local relay owns authorization and the GPU lock."""
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import re
import shutil
import statistics
import struct
import subprocess
import tempfile
import time

if __package__:
    from . import codex_780m as bridge
    from .mesurer_acro import fresh
    from .mesurer_pompidou import startup_device
else:
    import codex_780m as bridge
    from mesurer_acro import fresh
    from mesurer_pompidou import startup_device

TRACE = "frame,seconds,x,y,z,qw,qx,qy,qz,marks,split1,split2,split3".split(",")
TIMING = "ms,physics_ms,record_ms,wait_ms,acquire_ms,fov".split(",")
PROFILE = {
    "IKAROS": "0.42.0", "Protocol": "verrieres-sport-v1", "Mode": "Sport",
    "Camera": "fpv", "API": "vulkan", "Resolution": "1920 x 1200",
    "Present": "immediate", "Fullscreen": "yes", "Profile": "extreme110",
    "Frame cap": "0", "Internal": "2112 x 1320", "Reflection": "2112 x 1320",
    "Shadow": "3072", "MSAA": "4", "Temporal AA": "on", "Dynamic city": "on",
    "HUD": "on", "Weather": "clear", "Lighting": "day", "Warmup": "72",
    "Ticks per frame": "8", "Ranked": "no", "Marks": "8",
}


def require(ok, message):
    if not ok:
        raise ValueError(f"Vol Vulkan • {message}")


def route_key(job):
    route = next((k for k in bridge.SPORT_FLIGHTS if job.get(k)), None)
    require(route and bridge.valid_verrieres(job), "demande de vol incompatible")
    return route


def key(job):
    return route_key(job).replace("_", "-") + "-" + bridge.validate_id(job["id"])


def flight_device(log, model, navigation):
    if navigation:
        # A fourth check follows the untimed draw of the expanded map.
        checks = [line for line in log.splitlines() if line.startswith("Contrôle Vulkan • ")]
        require(len(checks) == 4 and checks[3] == checks[2], "périphérique Vulkan de la carte absent ou différent")
        log = "\n".join(checks[:3])
    return startup_device(log, model)


def load_trace(path, columns):
    with path.open(newline="") as stream:
        reader = csv.reader(stream)
        require(next(reader, None) == columns, f"colonnes incorrectes • {path.name}")
        rows = list(reader)
    require(8 <= len(rows) <= 14400 and all(len(r) == len(columns) for r in rows), "trace incomplète")
    return rows


def analyse(reference, recorded, seconds):
    require(len(reference) == len(recorded), "nombre de poses différent de la référence CPU")
    marks, splits, times = 0, [0., 0., 0.], [[], [], []]
    for i, (ref, actual) in enumerate(zip(reference, recorded, strict=True)):
        values = [float(v) for v in actual]
        require(all(math.isfinite(v) for v in values), f"valeur non finie à l’image {i}")
        require(actual[0] == ref[0] == str(i) and actual[9] == ref[9]
                and all(abs(float(a) - b) <= 1.e-6 for a, b in zip(ref, values[:len(TRACE)], strict=True)),
                f"écart de trajectoire à l’image {i}")
        require(abs(values[1] - (i+1)/60.) <= (1.e-7 if i+1 < len(recorded) else 7./480. + 1.e-7),
                "horloge physique incorrecte")
        ms, physics, record, wait, acquire, fov = values[len(TRACE):]
        require(0 < physics <= record + 1.e-5 and wait > 0 and acquire > 0 and
                record + wait + acquire <= ms + 1.e-5 and 78.999 <= fov <= 89.001,
                f"image ou caméra invalide • {i}")
        # A crossing belongs to the leg that led to it. Include the run-up in leg 1.
        times[int(marks >= 3) + int(marks >= 6)].append(ms)
        nxt = int(actual[9])
        require(marks <= nxt <= marks + 1 and (nxt < 8 or i+1 == len(recorded)), "balise manquée")
        for j, threshold in enumerate((3, 6, 8)):
            if marks < threshold <= nxt:
                require(values[10+j] > 0., "temps de secteur manquant")
                splits[j] = values[10+j]
            require(values[10+j] == splits[j], "temps de secteur incohérent")
        marks = nxt
    require(marks == 8 and abs(sum(splits) - seconds) < 1.e-6, "arrivée ou chrono invalide")
    return splits, times


def stats(times):
    low = sorted(times, reverse=True)[:math.ceil(len(times)/100)]
    p99 = statistics.quantiles(times, n=100, method="inclusive")[-1]
    return (f"{len(times)} images • {1000/statistics.mean(times):.3f} i/s • "
            f"1 % bas {1000/statistics.mean(low):.2f} i/s • P99 {p99:.3f} ms • "
            f"pic {max(times):.3f} ms • {sum(t>1000/48 for t in times)} images > 20,83 ms")


def check_movie(path, meta, frames):
    # One second at the start gate and three seconds to read the result.
    count = frames + 60 + 180
    require(meta.get("Movie fps") == "60" and meta.get("Movie frames") == str(count),
            "durée de capture non conforme")
    streams = json.loads(subprocess.check_output(
        ["ffprobe", "-v", "error", "-show_streams", "-of", "json", path], text=True))["streams"]
    expected = {"codec_name": "h264", "width": 1920, "height": 1200, "pix_fmt": "yuv420p",
                "nb_frames": str(count), "avg_frame_rate": "60/1", "r_frame_rate": "60/1",
                "color_space": "bt709"}
    require(len(streams) == 1 and all(streams[0].get(k) == v for k, v in expected.items())
            and abs(float(streams[0]["duration"]) - count/60.) < 1.e-5,
            "film tronqué ou hors format")


def pad_summary(meta):
    kind = meta.get("Pad type")
    count = meta.get("Pad steps", "")
    status = meta.get("Pad status")
    require(kind in ("DualSense", "Xbox", "Gamepad", "none"), "type de manette invalide")
    require(re.fullmatch(r"[0-9]|10", count), "nombre d’étapes manette invalide")
    require(status in ("complete", "timeout", "disconnected", "skipped", "unavailable"),
            "état de la manette invalide")
    require(status != "complete" or (count == "10" and kind != "none"), "validation manette incomplète")
    result = "validée" if status == "complete" else "non validée"
    return f"Manette • {kind} • {count}/10 étapes • {status} • {result}"


def mission_report(name, meta, expected, csv_path, train, street=False):
    # Each timed phase uses the same flight path, without race marks.
    expected = {k: v for k, v in expected.items() if k not in ("Ticks per frame", "Marks")}
    phases = ("base", "mission")
    if street:
        phases = ("mission", "base", "base", "mission")
        expected.update({"IKAROS": "0.48.0", "Protocol": "ma-rue-v2", "Mode": "GPS",
                         "Camera": "fpv", "Start": "Rue Montorgueil", "Height": "5", "Home": "verified",
                         "Map": "on-off-off-on", "Frames": "1200", "Snapshots": "no"})
        label, mode = "Rue Montorgueil", "GPS"
    elif train:
        expected.update({"IKAROS": "0.47.0", "Protocol": "saint-lazare-v1", "Mode": "Sport",
                         "Camera": "follow", "Service": "6", "Frames": "1680", "Snapshots": "no"})
        require(re.fullmatch(r"[0-9]{1,5}", meta.get("Tracked ms", "")) and
                0 <= int(meta["Tracked ms"]) <= 25000, "durée de suivi incorrecte")
        expected["Tracked ms"] = meta["Tracked ms"]
        label, mode = "Départ de Saint-Lazare", "Sport suivi"
        objective = f"suivi {int(meta['Tracked ms']) / 1000:.2f} s sur 25 s"
    else:
        expected.update({"IKAROS": "0.46.0", "Protocol": "heure-bleue-v1", "Mode": "GPS",
                         "Camera": "photo", "Lighting": "blue", "Hold": "3", "Photo": "clean",
                         "Snapshots": "no"})
        label, mode, objective = "L’heure bleue", "GPS photo", "maintien 3 s"
    require(meta.keys() == expected.keys() | (set() if street else {"Frames", "Score"}) and
            all(meta[k] == v for k, v in expected.items()), f"GPU ou profil différent pour {label}")
    require(re.fullmatch(r"[1-9][0-9]{2,3}", meta["Frames"]), "nombre d’images invalide")
    if not street:
        require(re.fullmatch(r"0|[1-9][0-9]?|100", meta["Score"]), "score de mission invalide")
    n = int(meta["Frames"])
    rows = load_trace(csv_path, ["phase", "frame", "seconds", "x", "y", "z", "ms"])
    require(300 <= n <= 5400 and len(rows) == len(phases) * n, "phases de vol incomplètes")
    times = ([], [])
    for offset, row in enumerate(rows):
        phase, i = divmod(offset, n)
        require(row[0] == phases[phase] and row[1] == str(i),
                "ordre des phases ou des images incorrect")
        seconds, x, y, z, ms = map(float, row[2:])
        require(all(math.isfinite(v) for v in (seconds, x, y, z, ms)) and ms > 0 and
                abs(seconds - (i + 1) / 60.) <= 1.e-7, f"horloge ou pose invalide • {i}")
        require(not phase or row[2:6] == rows[i][2:6], f"trajectoires de vol différentes • {i}")
        times[1 if phases[phase] == "mission" else 0].append(ms)
    if street:
        # A hovering replay or another part of Paris must not be accepted.
        x0, y0, z0 = map(float, rows[0][3:6])
        require(math.hypot(x0 - 4177, z0 + 833) < 10 and abs(y0 - 11.73) < 1 and
                max(float(row[4]) for row in rows) - y0 > 1., "décollage Montorgueil invalide")
        require(math.hypot(float(rows[719][3]) - x0, float(rows[719][5]) - z0) > 15. and
                math.hypot(float(rows[n-1][3]) - x0, float(rows[n-1][5]) - z0) < 2.,
                "parcours aller-retour incomplet")
    base, mission = times
    delta = 100 * (statistics.mean(base) / statistics.mean(mission) - 1)
    return [
        name, f"IKAROS {meta['IKAROS']} • {meta['Renderer']} • {meta['Driver']} • {meta['Video driver']} • Vulkan plein écran 1920 × 1200",
        f"{mode} • Extrême 110 % • scène et reflets 2112 × 1320 • TAA • MSAA 4× • sans limiteur",
        "Rue Montorgueil • 5 m • retour vérifié • sans capture conservée" if street else
        f"{label} • score {meta['Score']}/100 • {objective} • hors classement • sans capture conservée",
        ("Sans mini-carte • " if street else "Sans mission • ") + stats(base),
        ("Avec mini-carte • " if street else "Avec mission • ") + stats(mission),
        f"Écart de cadence avec {'mini-carte' if street else 'mission'} • {delta:+.2f} % • trajectoires identiques",
        *(["Mini-carte active / inactive / inactive / active • " + " / ".join(
            f"{1000 / statistics.mean(t):.2f}" for t in (mission[:n], base[:n], base[n:], mission[n:])) +
            " i/s"] if street else []),
    ]


def guide_summary(root, model, job):
    name = key(job)
    data = root / "runs" / (name + ".txt")
    digest = fresh(data, job["debut_ns"])
    rows = data.read_text().splitlines()
    require(len(rows) == 5 and all(" = " in row for row in rows), "guide incomplet")
    meta = dict(row.split(" = ", 1) for row in rows)
    require(set(meta) == {"Menu Vulkan", "Menu final", "Pad type", "Pad steps", "Pad status"},
            "champs du guide incorrects")
    gpu = meta["Menu Vulkan"]
    require(gpu == meta["Menu final"] and gpu in (model, model + " (RADV PHOENIX)"),
            "périphérique du lanceur différent")
    pad, steps, status = meta["Pad type"], meta["Pad steps"], meta["Pad status"]
    require(pad in ("DualSense", "Xbox", "Gamepad", "none") and steps in "012345" and len(steps) == 1
            and status in ("complete", "timeout", "disconnected", "skipped", "unavailable")
            and (status == "complete") == (steps == "5") and (steps == "0" or pad != "none"),
            "étapes du guide invalides")
    return (f"{name}\nIKAROS 0.48 • Ma rue • lanceur Vulkan plein écran • {gpu}\n"
            f"Manette • {pad} • {steps}/5 étapes • {status} • commandes 6 à 10 uniquement • sans vol\n"
            f"{digest}  runs/{name}.txt\n")


def mystery_shots(count):
    shots = [f"-{i}.png" for i in range(count)] + ["-hud.png", "-pause.png", "-result.png"]
    if count == 25:
        shots.extend(["-iena-tour.png", "-iena-trocadero.png"])
    if count == 50:
        shots.append("-journal.png")
    return shots


def passport_menu(job, meta, renderer):
    required = {"Menu Vulkan": renderer, "Menu fullscreen": "1920x1200", "Passport tabs": "4",
                "Passport cards": "50", "Passport challenges": "71"}
    require(all(meta.get(k) == v for k, v in required.items()), "contrôle du passeport incomplet")
    kind, steps, status = (meta.get(k, "") for k in ("Pad type", "Pad steps", "Pad status"))
    require(kind in ("DualSense", "other", "none") and re.fullmatch(r"[0-8]/8", steps),
            "contrôle de la manette incorrect")
    if job.get("guide_passeport"):
        require(status in ("complete", "skipped", "timeout", "unavailable") and
                (status == "complete") == (steps == "8/8") and
                (kind != "none" or (steps == "0/8" and status in ("skipped", "unavailable"))),
                "résultat du guide manette incohérent")
    else:
        require((kind, steps, status) == ("none", "0/8", "simulated"), "guide manette non demandé")
    return "Passeport • 4 onglets • 50 cartes • 71 défis • " + (
        f"{kind} {steps} ({status})" if job.get("guide_passeport") else "commandes simulées")


def check_qualification(trace, motion):
    """Fixed-rate camera path, independent of the 50 Extreme GPS captures."""
    routes = ("Rivoli", "Seine", "Grand Palais", "Île aux Cygnes")
    lines = ["Équilibré • TAA • MSAA 4× • soleil • ville dynamique • sans limiteur"]
    with trace.open() as stream:
        rows = csv.reader(stream)
        require(next(rows, []) == "site,pass,frame,ms,render,reflection".split(","),
                "en-tête du parcours Équilibré incorrect")
        for lap in range(3):
            for site, label in enumerate(routes):
                times = []
                for i in range(300):
                    row = next(rows, [])
                    require(len(row) == 6 and row[:3] == [str(site), str(lap), str(i)]
                            and row[4] in ("90", "100") and row[5] in ("90", "100"),
                            "parcours Équilibré incomplet ou échelle invalide")
                    ms = float(row[3])
                    require(math.isfinite(ms) and ms > 0, "temps Équilibré incorrect")
                    times.append(ms)
                lines.append(f"{label} • {lap + 1}/3 • " + stats(times))
        require(next(rows, None) is None, "images Équilibré superflues")
    require(motion.stat().st_size == 4 * 300 * 720 * 225, "séquence de luminance incomplète")
    lines.append("Grenelle et Grand-Cerf • 2 sens • 300 vues par séquence • luminance 720 × 225 hors chrono")
    return lines


def mystery_report(root, job, name, files, meta, expected):
    # Absence of the version field identifies a historical 15-shot report.
    # Never infer the required coverage from the output being checked.
    version = job.get("paris_mystere_version", 1)
    passport = job.get("passeport", False)
    count = 50 if passport else 25 if version == 2 else 15
    expected.update({"IKAROS": "0.49.0", "Mode": "GPS", "Camera": "photo", "Warmup": "24",
                     "Protocol": f"paris-mystere-v{version}", "Marks": str(count)})
    if passport:
        menu = passport_menu(job, meta, expected["Renderer"])
        # Archived prototype requests predate the RC version field.
        expected.update({"IKAROS": job.get("passeport_version", "0.50.0"), "Protocol": "passeport-v1"})
        expected.update({key: meta[key] for key in ("Menu Vulkan", "Menu fullscreen", "Passport tabs",
                                                     "Passport cards", "Passport challenges", "Pad type",
                                                     "Pad steps", "Pad status")})
    require(meta == expected, "profil photo incorrect")
    rows = load_trace(files[1], ["place", "level", "frame", "ms", "score"])
    require(len(rows) == count * 125, f"{count} poses requises")
    scores, times = [], []
    for i, row in enumerate(rows):
        place, frame = divmod(i, 125)
        require(row[:3] == [str(place), str(place % 3), str(frame)], "ordre des poses incorrect")
        ms, score = float(row[3]), int(row[4])
        require(0 < ms < 60000 and 0 <= score <= 100, "mesure photo incorrecte")
        times.append(ms)
        if frame == 124:
            require(score >= 85, "photo non validée")
            scores.append(score)
    photos = [root / "runs" / (name + suffix) for suffix in mystery_shots(count)]
    hashes = [fresh(f, job["debut_ns"]) for f in files + photos]
    require(len(set(hashes)) == len(hashes), "vues répétées")
    for path in photos:
        with path.open("rb") as stream:
            header = stream.read(24)
        require(header[:8] == bytes.fromhex("89504e470d0a1a0a") and
                header[12:16] == b"IHDR" and header[16:] == struct.pack(">II", 1920, 1200),
                "format de référence incorrect")
    lines = [f"Vulkan • {expected['Renderer']} • {expected['Driver']} • {expected['Video driver']}",
             "Les Secrets de Paris • GPS • plein écran 1920 × 1200 • Extrême 110 %",
             f"{count} photos • notes de {min(scores)} à {max(scores)}/100 • trois niveaux",
             "Stationnaires hors changements de vue et encodage • " + stats(times)]
    if passport:
        lines.append(menu)
        if "passeport_version" in job:
            lines.append("IKAROS " + job["passeport_version"])
        if job.get("qualification"):
            extra = [root / "runs" / (name + suffix) for suffix in ("-balanced.csv", "-motion.y8")]
            hashes.extend(fresh(f, job["debut_ns"]) for f in extra)
            lines.extend(check_qualification(*extra))
            photos.extend(extra)
    lines.extend(f"{digest}  {path.relative_to(root)}" for digest, path in zip(hashes, files + photos, strict=True))
    return "\n".join(lines) + "\n"


def boot_test(root,model,job):
    """Measure command to first successful menu present, never a 3D flight."""
    import psutil, threading, resource, sys
    app=root/bridge.SPORT_FLIGHTS["prologue"].app
    dest=root/"runs"/key(job)
    require(bridge.sport_source_id("prologue")==job["prologue_sources"],"Sources modifiées")
    require((root/"local/benchmark-gpu.txt").read_text().strip()==model,"Modèle inattendu")
    dest.mkdir()
    counters=[p for p in Path("/sys/class/drm").glob("card[0-9]*/device/gpu_busy_percent")
              if "-" not in p.parent.parent.name and (p.parent/"vendor").read_text().strip()=="0x1002"]
    records=[]
    def experience(work,mode,on):
        index=len(records)
        switch=work/"local/no-first-flight"
        if on:switch.unlink(missing_ok=True)
        else:switch.touch()
        env=dict(os.environ,SDL_RENDER_DRIVER="gpu",SDL_GPU_DRIVER="vulkan",SDL_VIDEO_DRIVER="wayland",
                 IKAROS_PROLOGUE_TRACE="1",IKAROS_PROLOGUE_CHECK="1",
                 XDG_CACHE_HOME=str(work/".work/cache"),MESA_SHADER_CACHE_DIR=str(work/".work/mesa"))
        for var in ["IKAROS_RESOURCES","IKAROS_NO_SPLASH","IKAROS_DISABLE_VULKAN","IKAROS_REBUILD"]:
            env.pop(var,None)
        log=dest/f"{index}.log"
        samples=[]
        startcpu=resource.getrusage(resource.RUSAGE_CHILDREN)
        command=["./jouer.sh","--menu"] if mode!="binaire" else ["./bin/ikaros_menu"]
        start=time.monotonic()
        proc=subprocess.Popen(command,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,env=env,cwd=work)
        target=psutil.Process(proc.pid)
        def telemetry():
            while proc.poll() is None:
                try:
                    children=[target]+target.children(recursive=True)
                    rss=screen=0
                    for p in children:
                        try:
                            n=p.memory_info().rss
                            rss+=n
                            if p.name()=="ikaros_prepare": screen+=n
                        except psutil.Error:pass
                    busy=None
                    if len(counters)==1:
                        try:busy=int(counters[0].read_text())
                        except (ValueError,OSError):pass
                    samples.append((time.monotonic()-start,rss,screen,busy))
                except psutil.Error:pass
                time.sleep(.15 if mode=="sources" else .019)
        meter=threading.Thread(target=telemetry,daemon=True)
        meter.start()
        elapsed=None
        output=""
        with log.open("x") as stream:
            for line in proc.stdout:
                if line.startswith("FirstFlight menu |"):elapsed=time.monotonic()-start
                output+=line
                stream.write(line)
                stream.flush()
        code=proc.wait(timeout=10)
        meter.join()
        endcpu=resource.getrusage(resource.RUSAGE_CHILDREN)
        require(code==0 and elapsed is not None, "menu absent "+output[-190:])
        devices=re.findall(r"^FirstFlight (?:prepare|menu|static|video) \| wayland \| gpu \| (.+?) \| \d+$",output,re.M)
        require(devices and len(devices)==len(re.findall(r"^FirstFlight (?:prepare|menu|static|video) ",output,re.M))
                and all(name.startswith(model) for name in devices),"Contexte Vulkan non vérifié "+output[-275:])
        movie="FirstFlight video | " in output
        if mode=="sources":
            require(movie==on and "FirstFlight prepare" in output and "[1/" in output,"Séquence de chargement invalide")
            require("FirstFlight playback failed" not in output, "Interruption de la cinématique")
            if on:
                require("FirstFlight media film.ivf 1280x720 30fps " in output and ".spv" in output,
                        "Film 720p ou compilation des shaders absents")
        frames=re.findall(r"FirstFlight frames (\d+) dropped (\d+)",output)
        cpu=(endcpu.ru_stime+endcpu.ru_utime)-(startcpu.ru_stime+startcpu.ru_utime)
        activity=[s[-1] for s in samples if s[-1]!=None]
        row=dict(mode=mode,auto=on,movie=movie,gpu=devices[0],seconds=round(elapsed,4),cpu_sec=round(cpu,3),
                 mean_gpu=round(statistics.mean(activity),2) if activity else None, samples=len(samples),
                 peak_MiB=round(max((s[1] for s in samples),default=0)/2**20,1), popup_MiB=round(max((s[2] for s in samples),default=0)/2**20,1),
                 frames=int(frames[0][0]) if frames else 0,dropped=int(frames[0][1]) if frames else 0)
        records.append(row)
        print(row,flush=True)
        (dest/"samples.json").write_text(json.dumps(records,indent=2))
    # ABBA design. Four fresh build trees, plus warm and prebuilt runs.
    for i,autoplay in enumerate((False,True,True,False)):
        with tempfile.TemporaryDirectory(prefix="ouverture-",dir=app.parent) as tmp:
            work=Path(tmp)
            for name in ("tools","tests","src","packaging"):
                shutil.copytree(app/name,work/name,ignore=shutil.ignore_patterns("__pycache__"))
            for name in ("CMakeLists.txt","flight.cfg","jouer.sh"):shutil.copy2(app/name,work/name)
            for name in ("docs","assets","fonts"):(work/name).symlink_to((app/name).resolve(),target_is_directory=True)
            (work/"local").mkdir()
            (work/"local/launcher.cfg").write_text("fullscreen=0\nlanguage=0\nvolume=12\nmusicVolume=75\n")
            experience(work,"sources",autoplay)
            experience(work,"chaud",not autoplay)
            experience(work,"chaud",autoplay)
            (work/"bin").mkdir()
            for exe in ("ikaros_menu","ikaros","ikaros_gpu"):
                shutil.copy2(work/"build"/exe,work/"bin"/exe)
            (work/"bin/gpu").symlink_to(work/"build/gpu",target_is_directory=True)
            experience(work,"binaire",autoplay)
            experience(work,"binaire",not autoplay)
    text=boot_summary(root,model,job)
    report=root/"runs"/("bilan-"+key(job)+".txt")
    with report.open("x") as out:out.write(text)
    job.update(bilan=report.name,sha256=hashlib.sha256(report.read_bytes()).hexdigest())
    print(verify(root,model,job))


def boot_summary(root,model,job):
    dest=root/"runs"/key(job)
    raw=dest/"samples.json"
    hashes=[fresh(raw,job["debut_ns"])]
    rows=json.loads(raw.read_text())
    require(len(rows)==20,"Campagne incomplète")
    for i,row in enumerate(rows):
        f=dest/f"{i}.log"
        hashes.append(fresh(f,job["debut_ns"]))
        require(row["gpu"].startswith(model) and ("FirstFlight menu | wayland | gpu | "+row["gpu"]) in f.read_text(),"Périphérique non validé")
    lines=[rows[0]["gpu"]+" • SDL GPU • Vulkan • Wayland • ouverture du lanceur"]
    for mode in ("sources","chaud","binaire"):
        for on in (False,True):
            subset=[r for r in rows if r["mode"]==mode and r["auto"]==on]
            seconds=[r["seconds"] for r in subset]
            lines.append(f"{mode} / auto {int(on)} / n={len(subset)} / médiane {statistics.median(seconds):.3f} s / [{min(seconds):.3f}, {max(seconds):.3f}] / pertes "+str(sum(r["dropped"] for r in subset)))
    return "\n".join(lines+hashes)+"\n"


def prologue_report(root, model, job):
    folder = root/"runs"/key(job)
    lines = ["IKAROS 0.50 • Vulkan • Extrême 110 % hors écran • tournage sans mesure de performances"]
    for city in ("lac", "perth", "paris"):
        meta, data, log, video = (folder/(city+ext) for ext in (".txt", ".camera", ".log", ".mp4"))
        hashes = [fresh(f,job["debut_ns"]) for f in (meta,log)]
        rows = data.read_text().splitlines()
        if not rows:
            continue
        hashes.extend(fresh(f,job["debut_ns"]) for f in (data,video))
        report = meta.read_text().splitlines()
        checks = [line for line in log.read_text().splitlines() if line.startswith("Contrôle Vulkan • ")]
        require(len(checks) >= 2 and len(set(checks)) == 1, "contrôle Vulkan incomplet")
        api,way,renderer,driver = checks[0].split(" • ")
        require(way=="wayland" and renderer.startswith(model) and driver.lower() in ("radv","mesa radv") and
                report == [f"IKAROS 0.50 • {city} • Vulkan • {renderer} • {driver} • {way}",
                           "Hors écran • 1920x1200 • Extrême 110 % • 2112x1320 • reflets 110 % • TAA • MSAA 4x",
                           f"{len(rows)} images • sans chronométrage"], "profil de tournage incorrect")
        stream = json.loads(subprocess.check_output(["ffprobe","-v","error","-show_streams","-of","json",video]))["streams"]
        require(len(stream)==1 and stream[0]["width"]==1920 and stream[0]["height"]==1200 and
                stream[0]["r_frame_rate"]=="30/1" and int(stream[0]["nb_frames"])==len(rows),"vidéo incomplète")
        lines.append(report[0]+f" • {len(rows)} vues • "+hashlib.sha256("".join(hashes).encode()).hexdigest())
    require(len(lines)>1, "aucune prise")
    return "\n".join(lines)+"\n"


def record_prologue(root, model, job):
    flight = bridge.SPORT_FLIGHTS["anneaux"]
    app = root / flight.app
    build = app/"build"
    dest = root/"runs"/key(job)
    require(build.resolve()==build and bridge.sport_source_id("anneaux")==job[flight.sources],"sources ou build")
    subprocess.run(["cmake","--build",build,"--parallel","4","--target","ikaros_anneaux"],cwd=app,check=True)
    dest.mkdir()
    with tempfile.TemporaryDirectory(prefix="camera-",dir=app.parent) as tmp:
        folder=Path(tmp)
        for directory in ("assets","docs","src","fonts","tools"):
            (folder/directory).symlink_to((app/directory).resolve(),target_is_directory=True)
        shutil.copyfile(app/"flight.cfg",folder/"flight.cfg")
        (folder/"local").mkdir()
        pin=root/"local/benchmark-gpu.txt"
        require(pin.read_text().strip()==model,"modèle")
        shutil.copyfile(pin,folder/"local"/pin.name)
        env=os.environ.copy()
        env.pop("IKAROS_RESOURCES",None)
        for city in ("lac","perth","paris"):
            data=folder/(city+".camera")
            shutil.copyfile(root/"docs/v116"/data.name,data)
            shutil.copyfile(data,dest/data.name)
            meta=folder/(city+".txt")
            log=dest/(city+".log")
            if not data.stat().st_size:
                log.write_text("hors sélection")
                (dest/meta.name).write_text("hors sélection")
                continue
            with log.open("x") as out:
                result=subprocess.run([build/"ikaros_anneaux","--apercus-"+city],cwd=folder,
                                      stdout=out,stderr=subprocess.STDOUT,env=env,timeout=650)
            require(result.returncode==0, "caméra "+city+" • "+log.read_text()[-260:])
            shutil.copyfile(meta,dest/meta.name)
            (folder/"captures"/("inspection-anneaux-"+city+".mp4")).rename(dest/(city+".mp4"))
    text=prologue_report(root,model,job)
    report=root/"runs"/("bilan-"+key(job)+".txt")
    with report.open("x") as out:
        out.write(text)
    job.update(bilan=report.name, sha256=hashlib.sha256(report.read_bytes()).hexdigest())
    print(verify(root, model, job))


def summary(root, model, job):
    if job.get("prologue"):
        return boot_summary(root,model,job)
    if job.get("anneaux"):
        return prologue_report(root, model, job)
    if job.get("suite_manette"):
        return guide_summary(root, model, job)
    name = key(job)
    halles = job.get("ventre_sport", False)
    sentier = job.get("sentier_sport", False)
    navigation = job.get("navigation_paris", False)
    title = "Les Secrets du Sentier" if sentier else "Le Ventre de Paris" if halles else "Les Trois Verrières"
    labels = (("Grand-Cerf", "Saint-Denis", "Passage du Caire") if sentier or navigation else
              ("Saint-Eustache", "Canopée", "Ferronnerie") if halles else ("Panoramas", "Jouffroy", "Verdeau"))
    runs = root / "runs"
    files = [runs / f"{name}.txt", runs / f"{name}.csv"]
    paired = job.get("heure_bleue") or job.get("saint_lazare") or job.get("ma_rue") or job.get("paris_mystere") or job.get("passeport")
    if not paired:
        files.append(runs / f"reference-{name}.csv")
    files.append(runs / f"vulkan-{name}.txt")
    hashes = [fresh(f, job["debut_ns"]) for f in files]
    video, renderer, driver = flight_device(files[-1].read_text(), model, navigation)
    meta = {}
    for line in files[0].read_text().splitlines():
        field, sep, value = line.partition(" = ")
        require(sep and field not in meta, "déclaration de profil invalide")
        meta[field] = value
    expected = {**PROFILE, "Renderer": renderer, "Driver": driver, "Video driver": video}
    if job.get("paris_mystere") or job.get("passeport"):
        return mystery_report(root, job, name, files, meta, expected)
    if paired:
        pad = None
        if job.get("ma_rue") and job.get("manette"):
            require(meta.pop("Menu Vulkan", None) == renderer, "périphérique du lanceur différent")
            pad = pad_summary({k: meta.pop(k, None) for k in ("Pad type", "Pad steps", "Pad status")})
        lines = mission_report(name, meta, expected, files[1], job.get("saint_lazare"), job.get("ma_rue"))
        if pad:
            lines.append("Ma rue • " + pad)
        lines.extend(f"{digest}  {path.relative_to(root)}" for digest, path in zip(hashes, files, strict=True))
        return "\n".join(lines) + "\n"
    if navigation:
        expected.update({"IKAROS": "0.45.0", "Protocol": "navigation-paris-v1", "Snapshots": "no",
                         "Navigation": "Rue Montorgueil", "Flight": "free"})
    elif sentier:
        expected.update({"IKAROS": "0.44.0", "Protocol": "sentier-sport-v1", "Snapshots": "no"})
    elif halles:
        expected.update({"IKAROS": "0.43.0", "Protocol": "ventre-sport-v1", "Snapshots": "no"})
    require(all(meta.get(k) == v for k, v in expected.items()), "GPU, parcours ou profil différent")
    measured = load_trace(files[1], TRACE + TIMING)
    require(meta.get("Frames") == str(len(measured)), "rapport tronqué")
    seconds = float(meta["Race seconds"])
    splits, times = analyse(load_trace(files[2], TRACE), measured, seconds)
    if meta.get("Snapshots") != "no" or job.get("film_verrieres"):
        files.extend(root / "captures" / f"{name}-{s}.png" for s in ("depart", "arrivee"))
        hashes.extend(fresh(f, job["debut_ns"]) for f in files[-2:])
        for path in files[-2:]:
            with path.open("rb") as stream:
                require(stream.read(24) == b"\x89PNG\r\n\x1a\n\0\0\0\rIHDR"+struct.pack(">II", 1920, 1200),
                        "capture de contrôle hors format")
        require(hashes[-2] != hashes[-1], "captures identiques au départ et à l’arrivée")
    if job.get("film_verrieres"):
        movie = root / "captures" / f"{name}.mp4"
        files.append(movie)
        hashes.append(fresh(movie, job["debut_ns"]))
        check_movie(movie, meta, len(measured))
        details = [f"Film • {len(measured)} images de vol + 60 au départ et 180 au bilan • 60 i/s",
                   "Capture avec lecture GPU et encodage • hors mesure de performances"]
    else:
        require("Movie frames" not in meta and "Movie fps" not in meta, "capture pendant la mesure")
        details = [("Vol libre • " if navigation else "Tour avec élan • ") + stats(sum(times, [])),
                   *(f"{label} • {split:.3f} s • {stats(part)}" for label, split, part in
                     zip(labels, splits, times, strict=True))]
    if navigation:
        context = ["Paris • HUD et mini-carte actifs • guidage vers Rue Montorgueil • hors classement",
                   f"Trajectoire de référence du Sentier • {seconds:.3f} s • 8 repères CPU, aucune balise en vol libre",
                   "Grande carte vérifiée après le vol, hors chronométrage"]
        if job.get("manette"):
            context.append(pad_summary(meta))
    else:
        context = [f"{title} • 8/8 balises • {seconds:.3f} s • HUD actif • pilote automatique hors classement"]
    return "\n".join([
        name, f"IKAROS {meta['IKAROS']} • {renderer} • {driver} • {video} • Vulkan plein écran 1920 × 1200",
        "Sport FPV • Extrême 110 % • scène et reflets 2112 × 1320 • TAA • MSAA 4× • sans limiteur",
        *context,
        *details,
        *(f"{digest}  {path.relative_to(root)}" for digest, path in zip(hashes, files, strict=True))
    ]) + "\n"


def verify(root, model, job):
    report = root / "runs" / f"bilan-{key(job)}.txt"
    require(job["bilan"] == report.name and fresh(report, job["debut_ns"]) == job["sha256"],
            "bilan absent ou altéré")
    text = report.read_text()
    require(text == summary(root, model, job), "fichiers du vol modifiés")
    return text.rstrip()


def run(root, model, job):
    if job.get("prologue"):
        return boot_test(root,model,job)
    if job.get("anneaux"):
        return record_prologue(root, model, job)
    name = key(job)
    route = route_key(job)
    flight = bridge.SPORT_FLIGHTS[route]
    navigation = route == "navigation_paris"
    blue = route == "heure_bleue"
    train = route == "saint_lazare"
    street = route == "ma_rue"
    passport = route == "passeport"
    if passport:
        require(job.get("passeport_version") == "0.50.0", "nouvelle demande passeport 0.50 stable requise")
    mystery = route == "paris_mystere" or passport
    paired = train or blue or street or mystery
    title = ("Les Secrets de Paris" if mystery else "Rue Montorgueil" if street else "Départ de Saint-Lazare" if train else "L’heure bleue" if blue else "Paris en vol libre vers Rue Montorgueil" if navigation else
             "Les Secrets du Sentier" if job.get("sentier_sport") else
             "Le Ventre de Paris" if job.get("ventre_sport") else "Les Trois Verrières")
    if mystery and not passport:
        require(job.get("paris_mystere_version") == 2, "nouvelle demande Paris Mystère v2 requise")
    sources = job[flight.sources]
    course = flight.trace
    protocol = "paris-mystere" if passport else route.replace("_", "-")
    app = root / flight.app
    build = app / "build"
    require(build.resolve() == build, "chemin de compilation incorrect")
    pin = root / "local/benchmark-gpu.txt"
    require(pin.read_text().strip() == model, "GPU attendu différent du modèle configuré")
    require(bridge.sport_source_id(route) == sources, "sources Sport modifiées")
    subprocess.run(["cmake", "-S", app, "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release"], check=True, cwd=app)
    targets = ["ikaros_gpu"] if paired else [f"{course}_test", "ikaros_gpu"]
    if passport or (street and job.get("manette")):
        targets.append("ikaros_menu")
    subprocess.run(["cmake", "--build", build, "--parallel", "4", "--target", *targets],
                   check=True, cwd=app)
    require(bridge.sport_source_id(route) == sources, "sources modifiées pendant la compilation")
    runs = root / "runs"
    if job.get("film_verrieres"):
        (root / "captures").mkdir(exist_ok=True)
    env = os.environ.copy()
    env.pop("IKAROS_RESOURCES", None)
    with tempfile.TemporaryDirectory(prefix="sport-", dir=build if passport else app.parent) as tmp:
        folder = Path(tmp)
        for directory in ("assets", "fonts", "docs", "tools", "src"):
            (folder/directory).symlink_to((app/directory).resolve(), target_is_directory=True)
        shutil.copyfile(app/"flight.cfg", folder/"flight.cfg")
        (folder/"local").mkdir()
        shutil.copyfile(pin, folder/"local"/pin.name)
        ref = folder/"cpu.csv"
        if not paired:
            subprocess.run([build/f"{course}_test", "--trace", ref], cwd=folder, env=env, check=True)
        cmd = [build/"ikaros_gpu", f"--{protocol}-test" if paired else f"--{protocol}"]
        menu_fields = []
        if passport:
            if job.get("qualification"):
                cmd.append("--qualification")
            flag = "--passeport-manette" if job.get("guide_passeport") else "--passeport-test"
            try:
                menu = subprocess.check_output([build/"ikaros_menu", flag], cwd=folder, env=env,
                                               stderr=subprocess.STDOUT, text=True, timeout=210)
            except subprocess.CalledProcessError as e:
                raise ValueError(f"Passeport • {(e.output or '')[-370:]}") from e
            menu_fields = [line for line in menu.splitlines()
                           if line.startswith(("Menu Vulkan = ", "Menu fullscreen = ", "Passport tabs = ",
                                               "Passport cards = ", "Passport challenges = ", "Pad type = ",
                                               "Pad steps = ", "Pad status = "))]
            fields = dict(line.split(" = ", 1) for line in menu_fields)
            require(len(menu_fields) == 8 and fields.get("Menu Vulkan", "").startswith(model),
                    "contrôle du lanceur incomplet")
            print(passport_menu(job, fields, fields["Menu Vulkan"]), flush=True)
            require(list((folder/"local").iterdir()) == [folder/"local"/pin.name], "écriture du profil pilote")
        elif street and job.get("manette"):
            try:
                resume = job.get("suite_manette", False)
                flag = "--ma-rue-suite" if resume else "--ma-rue-manette"
                menu = subprocess.check_output([build/"ikaros_menu", flag], cwd=folder, env=env,
                                               stderr=subprocess.STDOUT, text=True, timeout=730 if resume else 1340)
            except subprocess.CalledProcessError as e:
                raise ValueError(f"Manette Ma rue • {(e.output or '')[-370:]}") from e
            menu_fields = [line for line in menu.splitlines()
                           if line.startswith(("Menu Vulkan = ", "Pad type = ", "Pad steps = ", "Pad status = "))]
            if resume:
                menu_fields.extend(line for line in menu.splitlines() if line.startswith("Menu final = "))
                require(list((folder/"local").iterdir()) == [folder/"local"/pin.name], "écriture du profil pilote")
                with (runs/f"{name}.txt").open("x") as stream:
                    stream.write("\n".join(menu_fields)+"\n")
                text = guide_summary(root, model, job)
                report = runs/f"bilan-{name}.txt"
                with report.open("x") as stream:
                    stream.write(text)
                job.update(bilan=report.name, sha256=hashlib.sha256(report.read_bytes()).hexdigest())
                print(verify(root, model, job))
                return
            require(len(menu_fields) == 4 and menu_fields[0].startswith(f"Menu Vulkan = {model}"),
                    "contrôle du lanceur incomplet")
            print(" • ".join(menu_fields), flush=True)
        elif job.get("manette"):
            cmd.append("--manette")
        if job.get("film_verrieres"):
            require(shutil.which("ffmpeg") and shutil.which("ffprobe"), "FFmpeg et FFprobe requis")
            cmd.append("--film-verrieres")
        mode = "GPS" if street else "GPS photo" if blue or mystery else "Sport suivi" if train else "Sport FPV"
        print(f"{title} • {mode} • Extrême 110 % • garder IKAROS au premier plan", flush=True)
        start = time.time_ns()
        try:
            log = subprocess.check_output(cmd, cwd=folder, env=env,
                                          stderr=subprocess.STDOUT, text=True)
        except subprocess.CalledProcessError as e:
            raise ValueError(f"{title} • {(e.output or '')[-370:]}") from e
        flight_device(log, model, navigation)
        stems = re.findall(rf"^Rapport • runs/({protocol}-([0-9]+))\.txt$", log, re.MULTILINE)
        require(len(stems) == 1 and int(stems[0][1]) >= start//1_000_000, "rapport ancien ou ambigu")
        stem = stems[0][0]
        if menu_fields:
            with (folder/"runs"/(stem + ".txt")).open("a") as out:
                out.write("\n".join(menu_fields) + "\n")
        require(list((folder/"local").iterdir()) == [folder/"local"/pin.name], "écriture du profil pilote")
        pairs = [] if paired else [(ref, runs/f"reference-{name}.csv")]
        outputs = [("runs", ".txt"), ("runs", ".csv")]
        if mystery:
            outputs.extend(("runs", suffix) for suffix in mystery_shots(50 if passport else 25))
            if job.get("qualification"):
                outputs.extend([("runs", "-balanced.csv"), ("runs", "-motion.y8")])
        if job.get("film_verrieres"):
            outputs.extend([("captures", "-depart.png"), ("captures", "-arrivee.png")])
        for area, suffix in outputs:
            pairs.append((folder/area/(stem+suffix), root/area/(name+suffix)))
        if job.get("film_verrieres"):
            pairs.append((folder/"captures"/(stem+".mp4"), root/"captures"/(name+".mp4")))
        for src, dst in pairs:
            fresh(src, job["debut_ns"])
            with src.open("rb") as inp, dst.open("xb") as out:
                shutil.copyfileobj(inp, out)
        with (runs/f"vulkan-{name}.txt").open("x") as out:
            out.writelines(s+"\n" for s in log.splitlines() if s.startswith("Contrôle Vulkan • "))
    text = summary(root, model, job)
    report = runs/f"bilan-{name}.txt"
    with report.open("x") as stream:
        stream.write(text)
    job.update(bilan=report.name, sha256=hashlib.sha256(report.read_bytes()).hexdigest())
    print(verify(root, model, job))
