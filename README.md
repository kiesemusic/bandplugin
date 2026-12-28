# Session Director

Akkordgesteuerte Band als VST3-Plugin von KieseMusic: E-Gitarre, Piano, Akustikgitarre, Bass, Drums, Streicher, Bläser, Mallets, Percussion, Synthies, Orgel und mehr spielen zu den Akkorden des Songs, mit vorausschauenden Überleitungen.

- `Source/core`: Engine ohne Framework (Harmonielehre, Patterns, Stimmen, Amps)
- `Source/plugin`: VST3-Hülle (JUCE 8)
- `oberflaeche`: Quelltext der Oberfläche, `python3 tools/ui.py` bündelt sie nach `ui`
- `tools`: Prüf- und Kalibrierwerkzeuge, `tests`: Host-Test
- Sample-Pakete: liegen als Artefakte der Abläufe „Sample-Paket“, „Sample-Paket 2“, „Sample-Paket 3“ und „Sample-Paket 5“ (Zweig `samples`)

Installation: siehe `INSTALLATION.txt`. Quellen und Lizenzen: siehe `CREDITS.md`.
