"""Rapport HTML local des mesures Vulkan. Données vérifiées par campagne_780m."""

from html import escape
from pathlib import Path
from statistics import median
from string import Template


def timeline(flights):
    """Un maximum par tranche de 50 ms. Les pointes isolées restent visibles."""
    bins = [0.0] * 600
    for flight in flights:
        t = 0.0
        for row in flight:
            i = min(int(t / 50), len(bins) - 1)
            bins[i] = max(bins[i], float(row["work_ms"]))
            t += float(row["ms"])
    return bins


def number(value):
    return f"{value:.2f}".replace(".", ",")


def plot(series, limit):
    def y(ms):
        return 132 - 122 * ms / limit

    path = " ".join(f"{i*2},{y(value):.2f}" for i, value in enumerate(series))
    grid = "".join(
        f'<path d="M{x},10 V132" stroke="#274151"/>' for x in range(0, 1200, 200)
    )
    lines = "".join(
        f'<line x1="0" x2="1200" y1="{y(1000/fps):.2f}" y2="{y(1000/fps):.2f}" '
        f'stroke="{color}" stroke-width="1.6" stroke-dasharray="7 6"/>'
        for fps, color in [(60, "#8caabc"), (48, "#ffb965")]
    )
    peak = max(series)
    at = series.index(peak) * 0.05
    label = f"Pic de travail de {number(peak)} ms vers {number(at)} s"
    ticks = "".join(f"<span>{i} s</span>" for i in range(0, 31, 5))
    return f"""<figure>
    <figcaption><strong>{label}</strong>
    <span><i></i>16,67 ms <i class="warn"></i>20,83 ms</span></figcaption>
    <svg role="img" aria-label="{label}" viewBox="0 0 1200 140" preserveAspectRatio="none">
      {grid}
      <polygon points="0,132 {path} 1200,132" fill="#16383e"/>
      <polyline points="{path}" fill="none" stroke="#6de6ce" stroke-width="1.75" vector-effect="non-scaling-stroke"/>
      {lines}
    </svg>
    <div class="ticks">{ticks}</div>
    </figure>"""


def camera_card(row, view):
    # Only route IDs and camera names already checked by the reader are used.
    name = row["reports"].split()[0] + "-" + row["camera"] + ".png"
    url = "../captures/" + escape(name, quote=True)
    total = row["passes"] * row["frames_per_pass"]
    count = row["below_48_total"]
    mirror = row["absolute_min_reflection_pct"] or 100
    return f"""<article>
      <a href="{url}" target="_blank" rel="noopener">
      <img loading="lazy" width="1920" height="1200" src="{url}" alt="Agrandir la vue {view}"></a>
      <div class="pad">
      <h3>{view}<b>{number(row['fps'])} <small>FPS</small></b></h3>
      <dl>
        <dt>1 % bas</dt><dd>{number(row['low_1pct_fps'])} FPS</dd>
        <dt>Travail médian</dt><dd>{number(row['work_median_ms'])} ms</dd>
        <dt>P99 du travail</dt><dd>{number(row['work_p99_ms'])} ms</dd>
        <dt>Pire image</dt><dd class="{'hot' if count else ''}">{number(row['absolute_worst_ms'])} ms</dd>
        <dt>Images sous 48 FPS</dt><dd class="{'hot' if count else ''}">{count} / {total}</dd>
        <dt>Scène / reflet min.</dt><dd>{row['absolute_min_scale_pct']} % / {mirror} %</dd>
      </dl></div></article>"""


def render(base, routes, views, rows, flights, timelines, version, device):
    passes = rows[0]["passes"]
    total = sum(r["frames"] for r in flights)
    slow = sum(r["below_48"] for r in flights)
    slow_views = sum(r["below_48_total"] for r in rows)
    view_total = sum(r["frames_per_pass"] * passes for r in rows)
    limit = max(24, *(max(line) * 1.05 for line in timelines.values()))
    sections = []
    tabs = []
    for route, label in routes.items():
        name = escape(label.split(" (")[0].replace("Lac alpin", "Val d’Or"))
        tabs.append(f'<a href="#{route}">{name}</a>')
        group = [r for r in flights if r["route"] == route]
        fps = median(r["fps"] for r in group)
        work = median(r["work_median_ms"] for r in group)
        peak = max(r["worst_ms"] for r in group)
        cards = "".join(
            camera_card(r, views[r["camera"]]) for r in rows if r["route"] == route
        )
        sections.append(f"""<section id="{route}">
        <div class="title"><h2>{name}</h2><a href="#debut">Retour ↑</a></div>
        <div class="lap"><strong>Vol FPV · 30 s</strong>
        <span>{number(fps)} FPS</span><span>{number(work)} ms de travail médian</span>
        <span>{number(peak)} ms pour la pire image</span></div>
        {plot(timelines[route], limit)}
        <div class="views">{cards}</div></section>""")
    page = Template(Path(__file__).with_suffix(".html").read_text(encoding="utf-8"))
    return page.substitute(
        version=escape(version),
        device=escape(device),
        mode=rows[0]["optimizations"],
        passes=passes,
        plural="s" if passes > 1 else "",
        base=escape(base.name),
        tabs="".join(tabs),
        sections="".join(sections),
        full=f"{slow} / {total}",
        cameras=f"{slow_views} / {view_total}",
        frames=rows[0]["frames_per_pass"],
    )
