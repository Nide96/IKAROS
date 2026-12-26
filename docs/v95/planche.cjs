const fs = require("fs"),
  vm = require("vm"),
  assert = require("assert");
const html = fs.readFileSync(
  "captures/paris95/Paris-9-inspection.html",
  "utf8",
);
function node() {
  return {
    children: [],
    dataset: {},
    style: { setProperty() {} },
    value: "",
    checked: false,
    innerHTML: "",
    add(b) {
      if (!this.children.length) this.value = b.value;
      this.children.push(b);
    },
    append(...b) {
      this.children.push(...b);
    },
    setAttribute(k, v) {
      this[k] = v;
    },
    replaceChildren(...b) {
      this.children = b;
    },
    showModal() {},
    close() {},
    scrollIntoView() {},
  };
}
const ids = Object.fromEntries(
  [...html.matchAll(/ id="(\w+)"/g)].map((m) => [m[1], node()]),
);
ids.mark.checked = true;
const ctx = {
  document: {
    createElement: node,
    createTextNode: (t) => t,
    getElementById: (k) => ids[k],
  },
  Image: node,
  Option: function (t, v) {
    this.value = v;
  },
  assert,
  console,
};
vm.runInNewContext(
  html.split("<script>")[1].split("</script>")[0] +
    `
assert.equal(selected.length,34);assert.equal(view,'haussmann-est');assert.equal(el('list').children.length,34)
for(const s of data.sites){
 choose(s);assert.equal(el('name').textContent,s.lieu)
 for(const k of s.vues.split(' ')){setView(k);assert(el('photo').src.startsWith('data:image/webp;base64,UklG'));assert.equal(el('target').hidden,k!==s.vues.split(' ')[0])}
}
for(const key of keys) {inspect(key);assert(el('photo').src.length>1500);assert(el('target').hidden)}
for(const [i,n] of [34,12,17,4,1].entries()){el('filters').children[i].onclick();assert.equal(selected.length,n)}
el('filters').children[0].onclick()
el('search').value='DOUAI';el('search').oninput();assert.equal(selected.length,1);assert.equal(site.id,11)
el('search').value='';refresh();el('plus').onclick();el('minus').onclick();el('reset').onclick()
el('cams').checked=el('probes').checked=true;draw();el('expand').onclick();el('close').onclick()
el('filters').children[1].onclick()
globalThis.first = selected
globalThis.mapBody = background + pins()
console.log('OK',keys.length,selected.length,data.alerts.length)
`,
  ctx,
);
// Planche imprimable, avec le fond du plan et les douze mêmes identifiants.
const sites = ctx.first;
assert.equal((ctx.mapBody.match(/data-id=/g) || []).length, 12);
const details = [
  "Le trottoir et sa bordure plongent dans un trou.",
  "Une cuvette déforme le terre-plein devant La Cigale.",
  "Deux buttes remplacent les rampes de la rotonde.",
  "Un arbre dans la chaussée, des fenêtres enterrées.",
  "Les talus coupent les baies de la rue basse.",
  "Le tracé piéton bute contre un mur.",
  "Deux chaussées débouchent sur des fenêtres.",
  "Des portes ordinaires ferment les deux extrémités.",
  "Une façade barre le passage après le coude.",
  "La dalle masque le bas des vitrines près de Jouffroy.",
  "Le trottoir recouvre plusieurs devantures.",
  "Une porte flotte à 88 cm du trottoir.",
];
let doc =
  '<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="1800" height="1560" font-family="Noto Sans"><style>.pin text{fill:#0a1a21;font-weight:800;font-size:30px;text-anchor:middle}</style>';
const rect = (x, y, w, h, fill, r = 0) =>
  (doc +=
    '<rect x="' +
    x +
    '" y="' +
    y +
    '" width="' +
    w +
    '" height="' +
    h +
    '" rx="' +
    r +
    '" fill="' +
    fill +
    '"/>');
const ivory = "#eff6f8",
  dim = "#b7cfdc",
  teal = "#69e1cd",
  orange = "#ff856d";
const label = (x, y, size, weight, color, t, anchor = "start") =>
  (doc +=
    '<text x="' +
    x +
    '" y="' +
    y +
    '" text-anchor="' +
    anchor +
    '" font-size="' +
    size +
    '" fill="' +
    color +
    '" font-weight="' +
    weight +
    '">' +
    t +
    "</text>");
rect(0, 0, 1800, 1560, "#09131d");
label(
  48,
  55,
  23,
  700,
  teal,
  "IKAROS    /    INSPECTION FPV    /    26.12.2026",
);
label(
  1752,
  55,
  22,
  500,
  dim,
  "217 cadrages    ·    Vulkan    ·    Radeon 780M    ·    Extrême 110 %",
  "end",
);
label(46, 125, 55, 750, ivory, "Paris 9ᵉ   /   12 priorités en vol rasant");
label(1752, 122, 23, 500, dim, "29 sites retenus dans le 9ᵉ", "end");
rect(48, 165, 964.8, 916.8, "#0d1925");
doc +=
  '<svg x="48" y="165" width="964.8" height="916.8" viewBox="2520 -3188 2010 1910" overflow="hidden">' +
  ctx.mapBody +
  "</svg>";
sites.forEach((s, i) => {
  const y = 165 + i * 77;
  if (i) rect(1046, y - 4, 706, 1, "#243949");
  rect(1046, y + 9, 48, 48, orange, 24);
  label(
    1070,
    y + 41,
    23,
    800,
    "#09131d",
    String(s.id).padStart(2, "0"),
    "middle",
  );
  label(1116, y + 28, 26, 700, ivory, s.lieu);
  label(1116, y + 57, 23, 400, dim, details[i]);
});
for (const [i, id] of [1, 4, 6].entries()) {
  const s = sites[id - 1],
    x = 48 + 576 * i;
  const png = fs.readFileSync(s.fichier, "base64");
  doc +=
    '<image x="' +
    x +
    '" y="1105" width="552" height="345" xlink:href="data:image/png;base64,' +
    png +
    '"/>';
  label(x, 1486, 24, 750, orange, String(id).padStart(2, "0"));
  label(x + 48, 1486, 24, 650, ivory, s.lieu);
}
label(
  48,
  1535,
  19,
  400,
  dim,
  "Tracés © contributeurs OpenStreetMap · ODbL 1.0     /     LiDAR HD IGN · Licence Ouverte 2.0     /     Images du jeu IKAROS",
);
label(1752, 1535, 19, 550, teal, "Limite du 9ᵉ en turquoise", "end");
fs.writeFileSync(".work/audit9/priorites.svg", doc + "</svg>");
