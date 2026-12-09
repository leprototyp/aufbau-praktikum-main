#!/usr/bin/env python3
"""
generate_graph.py

Liest YAML-Dateien und erzeugt daraus eine eigenständige HTML-Datei
(graph.html) mit einer interaktiven Cytoscape.js-Visualisierung.

Nutzung:
    python generate_graph.py
    # -> Lädt automatisch alle *.yaml-Dateien im aktuellen Verzeichnis
    
    # oder mit einzelner Datei:
    python generate_graph.py --input meine_daten.yaml --output mein_graph.html

Danach graph.html in VS Code per "Live Server"-Extension oder
"Simple Browser: Show" (Cmd/Ctrl+Shift+P) öffnen.

Struktur:
    - informatik.yaml: Learnities der Gruppe "Informatik"
    - work.yaml: Learnities der Gruppe "Work"
    - relations.yaml: Cross-group Beziehungen (optional)
"""

import argparse
import json
import sys
from pathlib import Path

import yaml

# Farben und Formen je Learnity-Typ
TYPE_STYLE = {
    "knowledge":  {"color": "#4C6EF5", "shape": "ellipse"},
    "skill":      {"color": "#40C057", "shape": "round-rectangle"},
    "experience": {"color": "#F59F00", "shape": "hexagon"},
    "artifact":   {"color": "#E64980", "shape": "diamond"},
  "group":      {"color": "#adb5bd", "shape": "round-rectangle"},
}
DEFAULT_STYLE = {"color": "#868E96", "shape": "ellipse"}

# Erlaubte Werte für "status"; fehlender Status gilt als "in progress"
STATUS_VALUES = ("done", "in progress")

# Linienstile je Beziehungstyp
RELATION_STYLE = {
    "requires":  {"color": "#E03131", "line": "solid",  "arrow": "triangle"},
    "builds_on": {"color": "#1971C2", "line": "solid",  "arrow": "triangle"},
  "refines":   {"color": "#7048E8", "line": "dashed", "arrow": "triangle"},
    "part_of":   {"color": "#868E96", "line": "dashed", "arrow": "none"},
    "produces":  {"color": "#2F9E44", "line": "solid",  "arrow": "triangle"},
    "applies":   {"color": "#F08C00", "line": "dotted", "arrow": "triangle"},
}
DEFAULT_RELATION = {"color": "#495057", "line": "solid", "arrow": "triangle"}


def get_relations(data: dict) -> list:
  """Return explicit relations plus skill hierarchy relations from the YAML fields."""
  relations = list(data.get("relations", []))
  existing = {
    (r.get("from"), r.get("to"), r.get("relation"))
    for r in relations
  }

  for skill in data.get("learnities", []):
    parent = skill.get("parent_skill_id")
    relation = skill.get("relationship_to_parent")
    if not parent or not relation:
      continue
    derived = {
      "from": parent,
      "to": skill["id"],
      "relation": relation,
    }
    key = (derived["from"], derived["to"], derived["relation"])
    if key not in existing:
      relations.append(derived)
      existing.add(key)

  return relations


def load_data(path: Path) -> dict:
    with open(path, "r", encoding="utf-8") as f:
        data = yaml.safe_load(f)
    if not data or "learnities" not in data:
        sys.exit(f"Fehler: '{path}' enthält keinen 'learnities'-Schlüssel.")
    return data


def load_all_yaml_files(folder_path: Path) -> dict:
    """
    Lädt alle YAML-Dateien aus einem Verzeichnis und führt sie zusammen.
    Learnities und Relations aus allen Dateien werden gesammelt.
    """
    all_learnities = []
    all_relations = []
    all_groups = []
    
    yaml_files = sorted(folder_path.glob("data/mikroprozessortechnik.yaml"))
    if not yaml_files:
        sys.exit(f"Fehler: Keine YAML-Dateien im Verzeichnis '{folder_path}' gefunden.")
    
    for yaml_file in yaml_files:
        with open(yaml_file, "r", encoding="utf-8") as f:
            data = yaml.safe_load(f)
        
        if data:
            all_learnities.extend(data.get("learnities", []))
            all_relations.extend(data.get("relations", []))
            all_groups.extend(data.get("groups", []))
    
    if not all_learnities:
        sys.exit(f"Fehler: Keine Learnities in den YAML-Dateien gefunden.")
    
    return {
        "learnities": all_learnities,
        "relations": all_relations,
        "groups": all_groups
    }


def build_elements(data: dict) -> list:
  elements = []
  ids = {l["id"] for l in data["learnities"]}
  relations = get_relations(data)
  group_info = {}
  for g in data.get("groups", []):
    for key in (g.get("id"), g.get("name")):
      if key:
        group_info[key] = g

  for l in data["learnities"]:
    style = TYPE_STYLE.get(l.get("type"), DEFAULT_STYLE)
    # keep status in data, but do NOT render status or status-color in the node label/color
    raw_status = str(l.get("status") or "in progress").strip().lower()
    if raw_status not in STATUS_VALUES:
      print(f"Warnung: Unbekannter Status '{raw_status}' bei '{l['id']}' "
            f"(erlaubt: {', '.join(STATUS_VALUES)}) - wird als 'in progress' gewertet.",
            file=sys.stderr)
      raw_status = "in progress"
    name = l.get("name", l["id"])
    label_text = name

    elements.append({
      "data": {
        "id": l["id"],
        "label": label_text,
        "type": l.get("type", "unknown"),
        "level": l.get("level", ""),
        "shortDescription": l.get("short_description", ""),
        "groblernziel": l.get("groblernziel", ""),
        "goals": l.get("goals", []),
        "evidences": l.get("evidences", []),
        "status": raw_status,
        # displayColor reflects the node TYPE only (no status override)
        "displayColor": style["color"],
        "color": style["color"],
        "shape": style["shape"],
      }
    })

  # Map id -> element for quick updates (needed for setting 'parent' for compound nodes)
  id_to_elem = {e["data"]["id"]: e for e in elements}

  # First handle grouping via 'group' field on learnities (Option 1)
  for l in data.get("learnities", []):
    g = l.get("group")
    if not g:
      continue
    # allow string or single-item list
    parent = None
    if isinstance(g, list):
      if len(g) == 0:
        continue
      if len(g) > 1:
        print(f"Warnung: Mehrere Gruppen für '{l['id']}' erkannt, verwende nur die erste: {g}")
      parent = g[0]
    else:
      parent = g
    if parent not in ids:
      style = TYPE_STYLE.get("group", DEFAULT_STYLE)
      parent_elem = {
        "data": {
          "id": parent,
          "type": "group",
          "level": "",
          "label": group_info.get(parent, {}).get("name", parent),
          "richtziel": group_info.get(parent, {}).get("richtziel", ""),
          "color": style["color"],
          "displayColor": style["color"],
          "shape": style["shape"],
        }
      }
      elements.append(parent_elem)
      id_to_elem[parent] = parent_elem
      ids.add(parent)
    # Cytoscape supports a single parent per node; assign it
    id_to_elem[l["id"]]["data"]["parent"] = parent

  # Then handle grouping relations (part_of) by setting node parent, create parent nodes if missing
  for r in relations:
    if r.get("relation") == "part_of":
      child = r["from"]
      parent = r["to"]
      if child not in ids:
        print(f"Warnung: Gruppierungs-Kante {r} referenziert unbekannte child-id, wird übersprungen.")
        continue
      if parent not in ids:
        # create a parent/group node automatically
        style = TYPE_STYLE.get("group", DEFAULT_STYLE)
        parent_elem = {
          "data": {
            "id": parent,
            "label": parent,
            "type": "group",
            "level": "",
            "color": style["color"],
            "displayColor": style["color"],
            "shape": style["shape"],
          }
        }
        elements.append(parent_elem)
        id_to_elem[parent] = parent_elem
        ids.add(parent)
      # set parent on child node so Cytoscape will render it as a compound node
      id_to_elem[child]["data"]["parent"] = parent

  # detect simple cycles in parent chains and remove them
  def has_parent_cycle(start_id):
    seen = set()
    cur = start_id
    while True:
      parent = id_to_elem.get(cur, {}).get("data", {}).get("parent")
      if not parent:
        return False
      if parent in seen:
        return True
      seen.add(parent)
      cur = parent

  for nid in list(id_to_elem.keys()):
    if has_parent_cycle(nid):
      print(f"Warnung: Zyklische parent-Beziehung entdeckt für '{nid}', parent-Zuordnung wird entfernt.")
      # remove the problematic parent assignment
      id_to_elem[nid]["data"].pop("parent", None)

  # Then create edges for non-grouping relations
  edge_idx = 0
  for r in relations:
    if r.get("relation") == "part_of":
      continue
    if r["from"] not in ids or r["to"] not in ids:
      print(f"Warnung: Kante {r} referenziert unbekannte id, wird übersprungen.")
      continue
    style = RELATION_STYLE.get(r.get("relation"), DEFAULT_RELATION)
    elements.append({
      "data": {
        "id": f"edge_{edge_idx}",
        "source": r["from"],
        "target": r["to"],
        "relation": r.get("relation", ""),
        "color": style["color"],
        "line": style["line"],
        "arrow": style["arrow"],
      }
    })
    edge_idx += 1

  return elements


HTML_TEMPLATE = """<!DOCTYPE html>
<html lang="de">
<head>
<meta charset="UTF-8">
<title>Learnity Graph</title>
<script src="https://cdnjs.cloudflare.com/ajax/libs/cytoscape/3.28.1/cytoscape.min.js"></script>
<style>
  html, body { margin: 0; height: 100%; font-family: -apple-system, Segoe UI, Roboto, sans-serif; background: #fafafa; }
  #header { padding: 10px 16px; background: #1e1e2e; color: white; display: flex; justify-content: space-between; align-items: center; }
  #header h1 { font-size: 16px; margin: 0; font-weight: 600; }
  #legend { display: flex; gap: 14px; font-size: 12px; }
  .legend-item { display: flex; align-items: center; gap: 5px; }
  .dot { width: 10px; height: 10px; border-radius: 50%; display: inline-block; }
  #sidebar { position: absolute; top: 56px; left: 0; bottom: 0; width: 260px; background: #ffffff; border-right: 1px solid #e9ecef; padding: 10px; overflow: auto; z-index: 9999; box-shadow: 2px 0 8px rgba(0,0,0,0.06); min-height: 120px; }
  #status-bar { position: absolute; left: 280px; right: 16px; top: 56px; height: 60px; background: #fff; border-bottom: 1px solid #eee; display: flex; flex-direction: column; justify-content: center; gap: 8px; padding: 6px 12px; z-index: 10000; }
  .bar-row { display: flex; align-items: center; gap: 12px; }
  .bar-label { width: 60px; font-size: 12px; font-weight: 600; color: #495057; }
  #status-progress, #evidence-progress { flex: 1; height: 12px; background: #f1f3f5; border-radius: 8px; overflow: hidden; display:flex; }
  .status-seg { height:100%; }
  #status-legend, #evidence-legend { display:flex; gap:12px; align-items:center; font-size:13px; }
  .tile { padding: 8px; border: 1px solid #ddd; border-radius: 6px; margin-bottom: 8px; cursor: pointer; background: #fff; }
  .tile:hover { background: #f8f9fa; }
  .tile-title { font-weight: 600; font-size: 13px; }
  .tile-sub { font-size: 12px; color: #666; margin-top: 4px; }
  #info-panel { margin-top: 12px; padding-top: 8px; border-top: 1px solid #eee; font-size: 13px; color: #222; }
  #info-panel p { margin: 4px 0; }
  .goal-list { margin: 4px 0 8px 0; padding-left: 18px; }
  .goal-list li { margin-bottom: 4px; }
  .goal-level { display: inline-block; font-size: 11px; padding: 0 5px; border-radius: 3px; background: #edf2ff; color: #3b5bdb; }
  .goal-hint, .goal-owner { color: #868e96; font-size: 12px; }
  #cy { position: absolute; left: 280px; top: 160px; right: 0; bottom: 0; z-index: 10; }
  #header { z-index: 30; }
  #controls { position: absolute; bottom: 16px; right: 16px; top: auto; background: white; padding: 8px 10px; border-radius: 8px; box-shadow: 0 2px 8px rgba(0,0,0,0.15); font-size: 12px; z-index: 10002; pointer-events: auto; }
  #controls button { display: block; width: 100%; margin: 3px 0; padding: 5px 8px; border: 1px solid #ddd; border-radius: 5px; background: #f5f5f5; cursor: pointer; font-size: 12px; }
  #controls button:hover { background: #e9ecef; }
  #error-box { display: none; position: absolute; top: 56px; left: 16px; right: 16px; background: #fff5f5; border: 1px solid #ffa8a8; color: #c92a2a; padding: 12px 16px; border-radius: 8px; font-size: 13px; white-space: pre-wrap; font-family: monospace; }
</style>
</head>
<body>
<div id="header">
  <h1 id="title">Learnity Graph</h1>
  <div id="legend">
    <span class="legend-item"><span class="dot" style="background:#4C6EF5"></span>knowledge</span>
    <span class="legend-item"><span class="dot" style="background:#40C057"></span>skill</span>
    <span class="legend-item"><span class="dot" style="background:#F59F00"></span>experience</span>
    <span class="legend-item"><span class="dot" style="background:#E64980"></span>artifact</span>
  </div>
</div>

<div id="sidebar">
  <h3 id="sidebar-title" style="margin:0 0 8px 0; font-size:14px;">Learnities</h3>
  <div id="tiles"></div>
  <div id="info-panel" style="display:none"></div>
</div>

<div id="status-bar">
  <div class="bar-row">
    <span class="bar-label">Status</span>
    <div id="status-progress"></div>
    <div id="status-legend"></div>
  </div>
  <div class="bar-row">
    <span class="bar-label">Evidenz</span>
    <div id="evidence-progress"></div>
    <div id="evidence-legend"></div>
  </div>
</div>
<div id="type-filter-bar" style="position: absolute; left: 280px; right: 16px; top: 128px; height: 24px; background: #fff; border-bottom: 1px solid #eee; display: flex; align-items: center; gap: 8px; padding: 4px 12px; z-index: 10001; font-size: 12px;">
  <span style="color: #666; font-weight: 500;">Filter nach Typ:</span>
  <button id="type-filter-knowledge" class="type-filter-btn" data-type="knowledge" style="background: #4C6EF5; color: white; border: 1px solid #3c52db; border-radius: 4px; padding: 4px 10px; cursor: pointer; font-size: 11px; font-weight: 500; opacity: 0.6; transition: all 0.2s;">knowledge</button>
  <button id="type-filter-skill" class="type-filter-btn" data-type="skill" style="background: #40C057; color: white; border: 1px solid #2d8a3d; border-radius: 4px; padding: 4px 10px; cursor: pointer; font-size: 11px; font-weight: 500; opacity: 0.6; transition: all 0.2s;">skill</button>
  <button id="type-filter-experience" class="type-filter-btn" data-type="experience" style="background: #F59F00; color: white; border: 1px solid #d98700; border-radius: 4px; padding: 4px 10px; cursor: pointer; font-size: 11px; font-weight: 500; opacity: 0.6; transition: all 0.2s;">experience</button>
  <button id="type-filter-artifact" class="type-filter-btn" data-type="artifact" style="background: #E64980; color: white; border: 1px solid #d33370; border-radius: 4px; padding: 4px 10px; cursor: pointer; font-size: 11px; font-weight: 500; opacity: 0.6; transition: all 0.2s;">artifact</button>
  <button id="type-filter-reset" style="background: #f1f3f5; color: #333; border: 1px solid #ddd; border-radius: 4px; padding: 4px 10px; cursor: pointer; font-size: 11px; margin-left: 12px;">Reset</button>
</div>
<div id="error-box"></div>
<div id="cy"></div>
<div id="controls">
  <button onclick="layoutHierarchical()">Hierarchisch (breadthfirst)</button>
  <button onclick="layoutCose()">Force-Layout (cose)</button>
  <button onclick="cy.fit()">Zoom: Alles anzeigen</button>
</div>

<script>
function showError(msg) {
  const box = document.getElementById('error-box');
  box.style.display = 'block';
  box.textContent = 'Fehler beim Laden des Graphen:\\n' + msg;
}

window.addEventListener('error', function(e) {
  showError(e.message + (e.filename ? ('\\n(' + e.filename + ':' + e.lineno + ')') : ''));
});

try {
  if (typeof cytoscape === 'undefined') {
    throw new Error('Cytoscape.js-Bibliothek konnte nicht geladen werden. Prüfe deine Internetverbindung ' +
      'oder ob cdnjs.cloudflare.com von deinem Browser/Netzwerk blockiert wird (z.B. durch einen ' +
      'Werbeblocker, Tracking-Schutz oder Firmen-Firewall).');
  }

  const elements = __ELEMENTS_JSON__;

  const cy = cytoscape({
    container: document.getElementById('cy'),
    elements: elements,
    style: [
      {
        selector: 'node',
        style: {
          'background-color': 'data(displayColor)',
          'shape': 'data(shape)',
          'label': 'data(label)',
          'color': '#1a1a1a',
          'font-size': 11,
          'text-valign': 'bottom',
          'text-margin-y': 6,
          'width': 42,
          'height': 42,
          'border-width': 2,
          'border-color': '#ffffff',
        }
      },
      {
        selector: 'edge',
        style: {
          'width': 2,
          'line-color': 'data(color)',
          'target-arrow-color': 'data(color)',
          'target-arrow-shape': 'data(arrow)',
          'line-style': 'data(line)',
          'curve-style': 'bezier',
          'label': 'data(relation)',
          'font-size': 9,
          'color': '#555',
          'text-background-color': '#fafafa',
          'text-background-opacity': 1,
          'text-background-padding': 2,
        }
      },
      {
        selector: 'node:selected',
        style: { 'border-color': '#000', 'border-width': 3 }
      },
      {
        selector: 'node:parent',
        style: {
          'background-opacity': 0,
          'shape': 'round-rectangle',
          'border-style': 'solid',
          'border-width': 2,
          'border-color': '#6c757d',
          'padding': 16,
          'width': 80,
          'height': 80,
          'label': 'data(label)'
        }
      }
    ],
    layout: { name: 'breadthfirst', directed: true, spacingFactor: 1.4, padding: 30 }
  });

  function escapeHtml(v) {
    return String(v == null ? '' : v).replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
  }

  // goal id -> {goal, node label}, used to resolve "evidences"
  const goalIndex = {};
  elements.forEach(e => {
    (e.data && Array.isArray(e.data.goals) ? e.data.goals : []).forEach(g => {
      if (g && typeof g === 'object' && g.id) goalIndex[g.id] = { goal: g, owner: e.data.label || e.data.id };
    });
  });

  function goalHtml(g) {
    if (g && typeof g === 'object') {
      const lvl = g.level ? '<span class="goal-level">' + escapeHtml(g.level) + '</span> ' : '';
      return lvl + escapeHtml(g.text || g.id || '');
    }
    return escapeHtml(g);
  }

  // status values from YAML -> display on the website
  const STATUS = {
    done:        { label: 'fertig',    icon: '★',  color: '#2f9e44' },
    in_progress: { label: 'in Arbeit', icon: '🔧', color: '#f59f00' },
  };
  function normStatus(s) { return String(s||'').trim().toLowerCase() === 'done' ? 'done' : 'in_progress'; }
  function statusInfo(s) { return STATUS[normStatus(s)]; }

  function showInfo(data) {
    const info = document.getElementById('info-panel');
    if (!info) return;
    info.style.display = 'block';
    const title = String(data.label || data.id || '').split('\\n')[0];
    let html = '<h4 style="margin:0 0 6px 0;">' + escapeHtml(title) + '</h4>';
    if (data.type) html += '<p><strong>Typ:</strong> ' + escapeHtml(data.type) + '</p>';
    if (data.status) html += '<p><strong>Status:</strong> ' + escapeHtml(statusInfo(data.status).label) + '</p>';
    if (data.level !== undefined && data.level !== '') html += '<p><strong>Level:</strong> ' + escapeHtml(data.level) + '</p>';
    if (data.richtziel) html += '<p><strong>Richtziel:</strong> ' + escapeHtml(data.richtziel) + '</p>';
    if (data.shortDescription) html += '<p><strong>Beschreibung:</strong> ' + escapeHtml(data.shortDescription) + '</p>';
    if (data.groblernziel) html += '<p><strong>Groblernziel:</strong> ' + escapeHtml(data.groblernziel) + '</p>';
    if (Array.isArray(data.goals) && data.goals.length) {
      html += '<p><strong>Ziele</strong> <span class="goal-hint">(Die Studierenden können …)</span></p><ul class="goal-list">'
        + data.goals.map(g => '<li>' + goalHtml(g) + '</li>').join('') + '</ul>';
    }
    if (Array.isArray(data.evidences) && data.evidences.length) {
      html += '<p><strong>Belegt Ziele:</strong></p><ul class="goal-list">' + data.evidences.map(id => {
        const hit = goalIndex[id];
        if (!hit) return '<li>' + escapeHtml(id) + ' <em>(unbekannt)</em></li>';
        return '<li>' + goalHtml(hit.goal) + ' <span class="goal-owner">– ' + escapeHtml(hit.owner) + '</span></li>';
      }).join('') + '</ul>';
    }
    info.innerHTML = html;
  }

  cy.on('tap', 'node', function(evt){
    const ele = evt.target;
    const data = ele.data();
    const children = (ele.children && ele.children()) || cy.collection();
    if (children.length > 0) {
      // parent node: toggle collapse
      const collapsed = ele.data('collapsed') === true;
      if (collapsed) {
        ele.data('collapsed', false);
        children.show();
        children.connectedEdges().show();
      } else {
        ele.data('collapsed', true);
        const all = children.union(children.descendants ? children.descendants() : cy.collection());
        all.connectedEdges().hide();
        all.hide();
      }
    } else {
      // leaf node: show info in the lower-left panel
      showInfo(data);
    }
    if (children.length > 0 && data.richtziel) showInfo(data);
  });

  window.layoutHierarchical = function() {
    cy.layout({ name: 'breadthfirst', directed: true, spacingFactor: 1.4, padding: 30, animate: false }).run();
  };
  window.layoutCose = function() {
    // use a non-animated cose layout to avoid flicker from many intermediate frames
    cy.layout({ name: 'cose', animate: false, nodeRepulsion: 8000, idealEdgeLength: 80 }).run();
  };
  window.cy = cy;

  // build left-side tiles and info panel
  (function buildSidebar(){
    try {
      const tiles = document.getElementById('tiles');
      const info = document.getElementById('info-panel');
      const nodes = elements.filter(e => e.data && e.data.id && e.data.type && (e.data.type !== 'group'));
      // show a visible count so user sees whether nodes were found
      const countBox = document.createElement('div');
      countBox.style.fontSize = '13px';
      countBox.style.color = '#333';
      countBox.style.marginBottom = '8px';
      countBox.textContent = nodes.length + ' Knoten';
      tiles.appendChild(countBox);
      if(nodes.length === 0){
        const empty = document.createElement('div');
        empty.style.color = '#666';
        empty.style.fontSize = '13px';
        empty.textContent = 'Keine Knoten zum Anzeigen.';
        tiles.appendChild(empty);
      }
      nodes.forEach(d => {
        const tile = document.createElement('div');
        tile.className = 'tile';
        const title = (d.data.label || d.data.id).split('\\n')[0];
        const st = statusInfo(d.data.status);
        const type = d.data.type || '';
        tile.dataset.id = d.data.id;
        tile.dataset.status = normStatus(d.data.status);
        tile.dataset.type = type;
        const tit = document.createElement('div');
        tit.className = 'tile-title';
        tit.textContent = title;
        // color badge on left
        const badge = document.createElement('span');
        badge.style.display = 'inline-block';
        badge.style.width = '10px';
        badge.style.height = '10px';
        badge.style.borderRadius = '50%';
        badge.style.background = st.color;
        badge.style.marginRight = '8px';
        // prepend badge to title
        tit.prepend(badge);
        const sub = document.createElement('div');
        sub.className = 'tile-sub';
        sub.textContent = st.icon + ' ' + st.label;
        tile.appendChild(tit);
        tile.appendChild(sub);
        tile.addEventListener('click', function(){
          const node = cy.getElementById(d.data.id);
          if(node && node.length > 0){
            cy.elements().unselect();
            node.select();
            cy.animate({ center: { eles: node }, zoom: 1.2, duration: 400 });
          }
          showInfo(d.data);
        });
        tiles.appendChild(tile);
      });
    } catch(err) {
      console.warn('Sidebar build failed', err);
    }
  })();

  // attach clickable header/sidebar title to reset filters and show full graph
  (function attachResetHandlers(){
    try{
      const title = document.getElementById('title');
      const sidebarTitle = document.getElementById('sidebar-title');
      const resetView = function(){ 
        try{ 
          window.clearFilter(); 
          window.clearTypeFilter();
          cy.fit(); 
        }catch(e){ console.warn('resetView', e); } 
      };
      if(title){ title.style.cursor = 'pointer'; title.addEventListener('click', resetView); }
      if(sidebarTitle){ sidebarTitle.style.cursor = 'pointer'; sidebarTitle.addEventListener('click', resetView); }
    }catch(e){ console.warn('attachResetHandlers', e); }
  })();
  // helper: filtering functions used by the status bar
  (function installFilters(){
    window._activeStatus = null;
    window._activeTypes = null; // null means all types shown; otherwise a Set of type strings
    
    // dim all nodes/edges/tiles whose node id is not in idSet
    window.applyNodeFilter = function(idSet){
      try{
        cy.nodes().forEach(n => { n.style('opacity', idSet.has(n.id()) ? 1 : 0.15); });
        cy.edges().forEach(e => {
          const hit = idSet.has(e.source().id()) || idSet.has(e.target().id());
          e.style('opacity', hit ? 1 : 0.12);
        });
        document.querySelectorAll('#tiles .tile').forEach(t => {
          t.style.display = idSet.has(t.dataset.id) ? '' : 'none';
        });
      }catch(err){console.warn('applyNodeFilter', err);}
    };

    window.applyFilter = function(k){
      const ids = new Set();
      cy.nodes().forEach(n => {
        if(normStatus(n.data('status')) === k) ids.add(n.id());
      });
      window.applyNodeFilter(ids);
    };

    window.clearFilter = function(){
      try{
        window._activeStatus = null;
        window._activeEvidence = null;
        cy.nodes().forEach(n => n.style('opacity', 1));
        cy.edges().forEach(e => e.style('opacity', 1));
        document.querySelectorAll('#tiles .tile').forEach(t => { t.style.display = ''; });
        window.updateSegmentStyles();
      }catch(err){console.warn('clearFilter', err);}
    };
    
    // Type filter functions
    window.applyTypeFilter = function(typeSet){
      try{
        // filter nodes by type
        cy.nodes().forEach(n => {
          const type = n.data('type');
          if(type === 'group'){ n.style('opacity', 1); return; }
          if(typeSet && typeSet.size > 0 && !typeSet.has(type)){
            n.style('opacity', 0.15);
          } else {
            n.style('opacity', 1);
          }
        });
        // filter edges: show if both endpoints are visible or if a node is visible
        cy.edges().forEach(e => {
          const srcOpacity = e.source().style('opacity');
          const tgtOpacity = e.target().style('opacity');
          if(srcOpacity == 1 && tgtOpacity == 1){
            e.style('opacity', 1);
          } else if(srcOpacity == 1 || tgtOpacity == 1){
            e.style('opacity', 0.3);
          } else {
            e.style('opacity', 0.12);
          }
        });
        // filter sidebar tiles
        document.querySelectorAll('#tiles .tile').forEach(t => {
          const type = t.dataset.type;
          if(!type || !typeSet || typeSet.size === 0){ t.style.display = ''; }
          else { t.style.display = typeSet.has(type) ? '' : 'none'; }
        });
      }catch(err){console.warn('applyTypeFilter', err);}
    };
    
    window.clearTypeFilter = function(){
      try{
        window._activeTypes = null;
        cy.nodes().forEach(n => n.style('opacity', 1));
        cy.edges().forEach(e => e.style('opacity', 1));
        document.querySelectorAll('#tiles .tile').forEach(t => { t.style.display = ''; });
        document.querySelectorAll('.type-filter-btn').forEach(b => { b.style.opacity = '0.6'; });
      }catch(err){console.warn('clearTypeFilter', err);}
    };
    
    window.updateTypeFilterStyles = function(){
      document.querySelectorAll('.type-filter-btn').forEach(b => {
        const type = b.dataset.type;
        if(window._activeTypes && window._activeTypes.has(type)){
          b.style.opacity = '1';
          b.style.boxShadow = '0 0 8px rgba(0,0,0,0.25)';
          b.style.filter = 'brightness(1.1)';
        } else if(window._activeTypes){
          b.style.opacity = '0.4';
          b.style.boxShadow = '';
          b.style.filter = '';
        } else {
          b.style.opacity = '0.6';
          b.style.boxShadow = '';
          b.style.filter = '';
        }
      });
    };
    
    window.updateSegmentStyles = function(){
      // highlight active segment + legend text in both bars
      const mark = function(selector, active){
        document.querySelectorAll(selector).forEach(el => {
          const on = !!active && el.dataset && el.dataset.status === active;
          if(el.classList.contains('status-seg')){ el.style.outline = on ? '3px solid rgba(0,0,0,0.08)' : ''; }
          else { el.style.fontWeight = on ? '700' : ''; }
        });
      };
      mark('#status-progress .status-seg, #status-legend > div', window._activeStatus);
      mark('#evidence-progress .status-seg, #evidence-legend > div', window._activeEvidence);
    };
  })();

  // build status bar above graph showing progress by status
  (function buildStatusBar(){
    try{
      const bar = document.getElementById('status-progress');
      const legend = document.getElementById('status-legend');
      const nodes = elements.filter(e => e.data && e.data.id && e.data.type && (e.data.type !== 'group'));
      const counts = {};
      nodes.forEach(n => {
        const s = normStatus(n.data.status);
        counts[s] = (counts[s] || 0) + 1;
      });
      const total = nodes.length || 1;
      // order segments
      const order = Object.keys(STATUS);
      // clear
      bar.innerHTML = '';
      legend.innerHTML = '';
      order.forEach(k => {
        const c = counts[k] || 0;
        if(c === 0) return;
        const w = Math.round(100 * c / total);
        const seg = document.createElement('div');
        seg.className = 'status-seg';
        seg.dataset.status = k;
        // segments are decorative; clicking is handled on the legend labels to avoid accidental clicks
        seg.style.width = w + '%';
        seg.style.background = STATUS[k].color;
        seg.title = (STATUS[k].label + ': ' + c);
        bar.appendChild(seg);
        const item = document.createElement('div');
        item.innerHTML = '<span style="margin-right:6px">' + STATUS[k].icon + '</span>' + STATUS[k].label + ' (' + c + ')';
        item.style.cursor = 'pointer';
        item.dataset.status = k;
        // clicking the legend text toggles the filter for that status
        item.addEventListener('click', function(){
          if(window._activeStatus === k){ window.clearFilter(); } else { window.clearFilter(); window._activeStatus = k; window.applyFilter(k); }
          window.updateSegmentStyles();
        });
        legend.appendChild(item);
      });
      // ensure segment + legend styles reflect no active filter
      window.updateSegmentStyles();
    }catch(err){console.warn('statusbar build failed', err);}    
  })();

  // build evidence bar: which goals are backed by evidences of experience/artifact nodes
  (function buildEvidenceBar(){
    try{
      const bar = document.getElementById('evidence-progress');
      const legend = document.getElementById('evidence-legend');
      const nodes = elements.filter(e => e.data && e.data.id && e.data.type && (e.data.type !== 'group'));
      // goal id -> ids of evidencing nodes, split by whether that node is completed
      const evidence = {};
      nodes.forEach(n => {
        if(!Array.isArray(n.data.evidences)) return;
        const done = normStatus(n.data.status) === 'done';
        n.data.evidences.forEach(gid => {
          const ev = evidence[gid] || (evidence[gid] = { done: [], pending: [] });
          (done ? ev.done : ev.pending).push(n.data.id);
        });
      });
      const cats = {
        belegt:    { label: 'belegt',    icon: '✔', color: '#2f9e44', goals: 0, ids: new Set() },
        in_arbeit: { label: 'in Arbeit', icon: '🔧', color: '#f59f00', goals: 0, ids: new Set() },
      };
      let total = 0;
      nodes.forEach(n => {
        (Array.isArray(n.data.goals) ? n.data.goals : []).forEach(g => {
          if(!g || typeof g !== 'object' || !g.id) return;
          total++;
          const ev = evidence[g.id];
          // goals without finished evidence (or without any evidence yet) are "in Arbeit"
          const k = (ev && ev.done.length) ? 'belegt' : 'in_arbeit';
          cats[k].goals++;
          // highlight the goal owner and the nodes providing the evidence
          cats[k].ids.add(n.data.id);
          if(ev) (k === 'belegt' ? ev.done : ev.pending).forEach(id => cats[k].ids.add(id));
        });
      });
      bar.innerHTML = '';
      legend.innerHTML = '';
      Object.keys(cats).forEach(k => {
        const c = cats[k];
        if(c.goals === 0) return;
        const seg = document.createElement('div');
        seg.className = 'status-seg';
        seg.dataset.status = k;
        seg.style.width = (100 * c.goals / (total || 1)) + '%';
        seg.style.background = c.color;
        seg.title = c.label + ': ' + c.goals + ' von ' + total + ' Zielen';
        bar.appendChild(seg);
        const item = document.createElement('div');
        item.innerHTML = '<span style="margin-right:6px">' + c.icon + '</span>' + c.label + ' (' + c.goals + ')';
        item.style.cursor = 'pointer';
        item.dataset.status = k;
        item.addEventListener('click', function(){
          if(window._activeEvidence === k){ window.clearFilter(); }
          else { window.clearFilter(); window._activeEvidence = k; window.applyNodeFilter(c.ids); }
          window.updateSegmentStyles();
        });
        legend.appendChild(item);
      });
      window.updateSegmentStyles();
    }catch(err){console.warn('evidencebar build failed', err);}
  })();

  // install type filter button handlers
  (function installTypeFilterHandlers(){
    try{
      document.querySelectorAll('.type-filter-btn').forEach(btn => {
        btn.addEventListener('click', function(){
          const type = btn.dataset.type;
          if(!window._activeTypes){
            window._activeTypes = new Set();
          }
          // toggle: if type is in the set, remove it; otherwise add it
          if(window._activeTypes.has(type)){
            window._activeTypes.delete(type);
          } else {
            window._activeTypes.add(type);
          }
          // if all types are deselected, clear the filter
          if(window._activeTypes.size === 0){
            window.clearTypeFilter();
          } else {
            window.applyTypeFilter(window._activeTypes);
            window.updateTypeFilterStyles();
          }
        });
      });
      // reset button
      const resetBtn = document.getElementById('type-filter-reset');
      if(resetBtn){
        resetBtn.addEventListener('click', function(){
          window.clearTypeFilter();
        });
      }
    }catch(err){console.warn('installTypeFilterHandlers', err);}
  })();

} catch (err) {
  showError(err.message);
}
</script>
</body>
</html>
"""


def render_html(elements: list, output_path: Path) -> None:
    html = HTML_TEMPLATE.replace("__ELEMENTS_JSON__", json.dumps(elements, ensure_ascii=False, indent=2))
    output_path.write_text(html, encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description="Learnity-Graph aus YAML als interaktive HTML-Datei erzeugen.")
    parser.add_argument("--input", default=None, help="Pfad zur einzelnen YAML-Datei (wenn nicht angegeben: alle YAML-Dateien im Verzeichnis)")
    parser.add_argument("--output", default="graph.html", help="Pfad zur Ausgabedatei (Default: graph.html)")
    args = parser.parse_args()

    output_path = Path(args.output)
    
    # Wenn --input angegeben: einzelne Datei laden, sonst alle YAML-Dateien laden
    if args.input:
        input_path = Path(args.input)
        if not input_path.exists():
            sys.exit(f"Fehler: Eingabedatei '{input_path}' nicht gefunden.")
        data = load_data(input_path)
    else:
        # Lade alle YAML-Dateien aus dem aktuellen Verzeichnis
        folder_path = Path.cwd()
        data = load_all_yaml_files(folder_path)

    elements = build_elements(data)
    render_html(elements, output_path)

    print(f"✓ {len(data['learnities'])} Learnities und {len(get_relations(data))} Beziehungen verarbeitet.")
    print(f"✓ Graph geschrieben nach: {output_path.resolve()}")
    print(f"  -> In VS Code öffnen und mit 'Live Server' starten, oder direkt im Browser öffnen.")


if __name__ == "__main__":
    main()
