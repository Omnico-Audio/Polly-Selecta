import pathlib
src = pathlib.Path(__file__).parent / 'src'
html = (src / 'template.html').read_text()
for tag, name in [('ENGINE', 'engine.js'), ('KIT', 'kit.js'), ('PRESETS', 'presets.js'), ('ATLAS', 'atlas-data.js'), ('REPORT', 'report.js'), ('MORE', 'more.js'), ('SIXTEEN', 'sixteen.js'), ('TOOL', 'tool.js'), ('LIBRARY', 'library.js'), ('APP', 'app.js')]:
    html = html.replace('/*__%s__*/' % tag, (src / name).read_text())
out = pathlib.Path(__file__).parent / 'dist'
out.mkdir(exist_ok=True)
(out / 'index.html').write_text(html)
print('built', len(html), 'bytes')
