# Learnity Graph – Testversion

Minimales Setup: YAML als Datenquelle, Python-Skript generiert daraus eine
interaktive Cytoscape.js-Visualisierung als eigenständige HTML-Datei.

## Dateien

- `learnities.yaml` – die Learnities (Knoten) und ihre Beziehungen (Kanten).
  Hier editierst du dein Datenmodell.
- `generate_graph.py` – liest die YAML-Datei und erzeugt `graph.html`.
- `graph.html` – fertige, interaktive Visualisierung (bereits generiert).

## In VS Code testen

1. Ordner in VS Code öffnen.
2. `graph.html` ansehen:
   - **Option A (einfachster Weg):** Rechtsklick auf `graph.html` →
     "Open with Live Server" (Extension "Live Server" von Ritwick Dey installieren,
     falls noch nicht vorhanden).
   - **Option B:** Befehlspalette (Cmd/Ctrl+Shift+P) → "Simple Browser: Show" →
     Pfad zur `graph.html` als `file:///...` eingeben.
   - **Option C:** Datei einfach doppelklicken / im normalen Browser öffnen.

3. Im Graph kannst du:
   - Knoten per Drag verschieben
   - Zoomen/Scrollen
   - Auf einen Knoten klicken → zeigt Typ und Level
   - Oben rechts zwischen hierarchischem Layout (dagre) und Force-Layout (cose) wechseln

## YAML anpassen

Learnity hinzufügen:

```yaml
  - id: neue_learnity
    name: "Neuer Lerninhalt"
    type: skill        # knowledge | skill | experience | artifact
    level: 2
```

Beziehung hinzufügen:

```yaml
  - from: neue_learnity
    to: ml_project
    relation: applies   # requires | builds_on | part_of | produces | applies
```

## Graph neu generieren

Nach jeder YAML-Änderung:

```bash
python generate_graph.py
```

(einmalig: `pip install pyyaml --break-system-packages`)

Dann `graph.html` im Browser neu laden (bei Live Server passiert das automatisch).

## Nächste Schritte, falls das zu klein wird

- Mehr Beziehungstypen / Knotentypen im Skript ergänzen (`TYPE_STYLE`, `RELATION_STYLE`)
- Bei > 50–100 Knoten: Filterfunktion einbauen (z.B. nach Typ oder Level ausblenden)
- Bei Bedarf für komplexe Abfragen (Pfadsuche, Musterererkennung): Migration zu Neo4j
