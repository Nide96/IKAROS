"""Vol visible sur le ThinkPad. Contrôles de la caméra et de la trace sans GPU."""

import hashlib
import json
import math
import re
import shutil
import subprocess
import time

if __package__:
    from . import mesurer_sdlgpu as sdl
    from .mesurer_acro import fresh
else:
    import mesurer_sdlgpu as sdl
    from mesurer_acro import fresh

FRAMES, SEAM = 9480, 3680
FIELDS = "frame,map,move,seconds,x,y,z,vx,vy,vz,qw,qx,qy,qz,dir_y,gas,pitch,roll,yaw"
PROFILE = {
    "IKAROS": sdl.VERSION,
    "Protocol": "freestyle-v1",
    "API": "vulkan",
    "Window": "1920 x 1200",
    "Fullscreen": "yes",
    "Present": "immediate",
    "Map": "Paris / Perth",
    "Camera": "fpv",
    "Mount": "18",
    "FOV": "83",
    "Frame cap": "60",
    "Profile": "medium",
    "MSAA": "4",
    "Temporal AA": "on",
    "Ticks per frame": "8",
    "Frames": str(FRAMES),
    "First Perth frame": str(SEAM),
}


def trace_times(cpu, rendered):
    # The renderer appends timing and actual camera direction to the state
    # serialized by the independent CPU test. No omitted or repeated poses.
    reference = cpu.read_text().splitlines()
    actual = rendered.read_text().splitlines()
    if (
        len(reference) != FRAMES + 1
        or len(actual) != len(reference)
        or reference[0] != FIELDS
        or actual[0] != FIELDS + ",ms,view_y,scale_pct"
    ):
        raise ValueError("Trace Freestyle incomplète")
    times = []
    for i, (state, row) in enumerate(zip(reference[1:], actual[1:])):
        pose, ms, view, scale = row.rsplit(",", 3)
        fields = state.split(",")
        city = "Paris" if i < SEAM else "Perth"
        dt, y = float(ms), float(view)
        if (
            pose != state
            or len(fields) != 19
            or fields[:2] != [str(i), city]
            or not abs(float(fields[3]) - (i + 1) / 60) < 1e-6
            or not math.isfinite(dt)
            or dt <= 0
            or not abs(float(fields[14]) - y) < 1e-5
            or not -1.00001 <= y <= 1.00001
            or (i in (SEAM - 1, SEAM) and (y < 0.995 or fields[2] != "sky"))
            or scale not in ("70", "90", "100")
        ):
            raise ValueError(f"Image Freestyle incohérente • {i}")
        times.append(dt)
    return times


def check_movie(path, ns):
    if path.is_symlink() or not path.is_file() or path.stat().st_mtime_ns < ns:
        raise ValueError("Enregistrement absent ou ancien")
    streams = json.loads(
        subprocess.check_output(
            ["ffprobe", "-v", "error", "-show_streams", "-of", "json", path]
        )
    )["streams"]
    video, audio = streams
    if (
        video["codec_name"] != "h264"
        or video["width"] != 1920
        or video["height"] != 1200
        or video["r_frame_rate"] != "60/1"
        or int(video["nb_frames"]) != FRAMES
        or audio["codec_name"] != "aac"
        or audio["sample_rate"] != "48000"
        or audio["channels"] != 2
        or any(not abs(float(s["duration"]) - FRAMES / 60) < 0.025 for s in streams)
    ):
        raise ValueError("Durée ou format de la capture incorrect")
    with path.open("rb") as source:
        return hashlib.file_digest(source, "sha256").hexdigest()


def summary(root, model, job, stem, startup=None):
    ns = job["debut_ns"]
    if not re.fullmatch(r"freestyle-[0-9]+", stem) or int(stem[10:]) < ns // 1_000_000:
        raise ValueError("Nom de rapport Freestyle invalide")
    runs = root / "runs"
    cpu = runs / f"reference-freestyle-{job['id']}.csv"
    txt = runs / (stem + ".txt")
    data = txt.with_suffix(".csv")
    hashes = [fresh(p, ns) for p in (cpu, txt, data)]
    lines = txt.read_text().splitlines()
    report = dict(s.split(" = ", 1) for s in lines)
    profile = PROFILE
    # Fresh captures must identify the build being published. Accept the
    # previous builds only when re-reading an archived result.
    if startup is None and report.get("IKAROS") in (
        "0.20.0-dev", "0.20.0-rc.1", "0.21.0-dev", "0.21.0-rc.1", "0.22.0-rc.1", "0.22.0-dev",
        "0.22.0-rc.1+paris", "0.23.0-dev", "0.30.0",
    ):
        profile = PROFILE | {"IKAROS": report["IKAROS"]}
    if len(report) != len(lines) or any(report.get(k) != v for k, v in profile.items()):
        raise ValueError("Profil Freestyle incompatible")
    device = sdl.device(
        report["Video driver"], report["Renderer"], report["Driver"], model
    )
    if startup is not None and device != startup:
        raise ValueError("Périphérique différent au démarrage")
    pauses = int(report["Focus pauses"])
    if not 0 <= pauses <= FRAMES:
        raise ValueError("Nombre de pauses incorrect")
    times = trace_times(cpu, data)
    if report.get("Recording") != ("H264/AAC" if job.get("record") else "none"):
        raise ValueError("Mode vidéo différent de la demande")
    files = [cpu, txt, data]
    if job.get("record"):
        files.append(root / "captures" / (stem + ".mp4"))
        hashes.append(check_movie(files[-1], ns))
    duration = sum(times) / 1000
    return (
        "\n".join(
            [
                stem,
                f"{device[1]} • {device[2]} • {device[0]} • Vulkan • 1920 × 1200 plein écran",
                "FPV • Acro • Paris → Perth • Moyen dynamique • MSAA 4× • TAA • limite 60 FPS",
                f"{FRAMES} images conformes à la trajectoire CPU • 158 s simulées • {pauses} pause(s) de fenêtre",
                f"Affichage hors pauses • {duration:.2f} s • {FRAMES / duration:.2f} FPS en moyenne",
                f"Intervalle maximal • {max(times):.2f} ms • première image de Perth • {times[SEAM]:.2f} ms",
                *(f"{p.name}  {h}" for p, h in zip(files, hashes)),
            ]
        )
        + "\n"
    )


def verify(root, model, job):
    name = f"bilan-freestyle-780m-{job['id']}.txt"
    path = root / "runs" / name
    if job["bilan"] != name or fresh(path, job["debut_ns"]) != job["sha256"]:
        raise ValueError("Bilan Freestyle absent ou modifié")
    text = path.read_text()
    if text != summary(root, model, job, text.partition("\n")[0]):
        raise ValueError("Données de vol modifiées")
    return text.rstrip()


def run(root, model, job, build):
    if not (
        job.get("freestyle")
        and job["backend"] == "sdlgpu"
        and job["passes"] == 1
        and job.get("medium")
        and job.get("taa")
        and not any(job.get(k) for k in ("offscreen", "acro", "mondes"))
    ):
        raise ValueError("Demande Freestyle invalide")
    cpu, gpu = build("freestyle_test"), build("ikaros_gpu")
    command = [gpu, "--freestyle"]
    if job.get("record"):
        if not shutil.which("ffmpeg") or not shutil.which("ffprobe"):
            raise ValueError("Enregistrement impossible sans FFmpeg et FFprobe")
        command.append("--record")
    path = root / "runs" / f"reference-freestyle-{job['id']}.csv"
    if path.exists() or path.is_symlink():
        raise ValueError("Référence déjà présente")
    subprocess.run([cpu, "--trace", path], cwd=root, check=True)
    print("Freestyle FPV Paris → Perth • conserver IKAROS au premier plan", flush=True)
    start = time.time_ns()
    try:
        output = subprocess.check_output(
            command, cwd=root, stderr=subprocess.STDOUT, text=True
        )
    except subprocess.CalledProcessError as exc:
        raise ValueError(f"Freestyle • {(exc.output or '')[-300:]}") from exc
    checks = [
        line.split(" • ")[1:]
        for line in output.splitlines()
        if line.startswith("Contrôle Vulkan • ")
    ]
    if len(checks) != 2 or len(checks[0]) != 3 or checks[0] != checks[1]:
        raise ValueError("Contrôles Vulkan absents ou incohérents")
    startup = sdl.device(*checks[0], model)
    names = re.findall(
        r"^Rapport • runs/(freestyle-[0-9]+)\.txt$", output, re.MULTILINE
    )
    if len(names) != 1 or int(names[0][10:]) < start // 1_000_000:
        raise ValueError("Rapport Freestyle ancien ou ambigu")
    text = summary(root, model, job, names[0], startup)
    path = root / "runs" / f"bilan-freestyle-780m-{job['id']}.txt"
    with path.open("x") as out:
        out.write(text)
    job.update(bilan=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest())
    print(verify(root, model, job))
