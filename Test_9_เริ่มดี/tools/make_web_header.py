# แปลง web/index.html → Bord_2_WebServer/web_page.h
# ใช้เมื่อแก้หน้าเว็บ:  python tools/make_web_header.py   (รันจากโฟลเดอร์ไหนก็ได้)
import pathlib, sys

sys.stdout.reconfigure(encoding="utf-8")   # path มีภาษาไทย → console Windows พิมพ์ไม่ได้ถ้าไม่ตั้ง
root = pathlib.Path(__file__).resolve().parent.parent
html = (root / "web" / "index.html").read_text(encoding="utf-8")
if ')rawliteral"' in html:
    raise SystemExit("index.html ห้ามมีข้อความ )rawliteral\"")

out = (
    "// ไฟล์นี้สร้างอัตโนมัติจาก web/index.html ด้วย tools/make_web_header.py\n"
    "// อยากแก้หน้าเว็บ: แก้ web/index.html แล้วรันสคริปต์ใหม่ (อย่าแก้ไฟล์นี้ตรง ๆ)\n"
    "#pragma once\n"
    "#include <pgmspace.h>\n"
    'const char INDEX_HTML[] PROGMEM = R"rawliteral(' + html + ')rawliteral";\n'
)
dst = root / "Bord_2_WebServer" / "web_page.h"
dst.write_text(out, encoding="utf-8", newline="\n")
print(f"wrote {dst} ({len(html.encode('utf-8'))} bytes of HTML)")
