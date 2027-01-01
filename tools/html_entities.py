"""Generate standard semicolon-terminated HTML5 references from Python."""
import html.entities
from pathlib import Path

rows = []
for name, value in sorted(html.entities.html5.items()):
    if name.endswith(";"):
        data = value.encode("utf-16-le")
        units = ",".join(str(int.from_bytes(data[i:i+2], "little")) for i in range(0,len(data),2))
        rows.append('{"%s",{%s}},' % (name,units))
Path("src/entities.inc").write_text("\n".join(rows)+"\n",encoding="ascii",newline="\n")
