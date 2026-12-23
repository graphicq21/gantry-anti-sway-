# แปลง web/index.html → Bord_2_WebServer/web_page.h (บีบอัด gzip แล้ว: เล็กลง ~3 เท่า โหลดไวขึ้นตอนสัญญาณอ่อน)
# ใช้เมื่อแก้หน้าเว็บ:  python tools/make_web_header.py   (รันจากโฟลเดอร์ไหนก็ได้)
import gzip, hashlib, pathlib, sys

sys.stdout.reconfigure(encoding="utf-8")   # path มีภาษาไทย → console Windows พิมพ์ไม่ได้ถ้าไม่ตั้ง
root = pathlib.Path(__file__).resolve().parent.parent
html = (root / "web" / "index.html").read_bytes().replace(b"\r\n", b"\n")
gz = gzip.compress(html, 9, mtime=0)       # mtime=0 → เนื้อหาเดิมได้ไฟล์เดิมเป๊ะ
tag = hashlib.sha1(html).hexdigest()[:12]  # ป้ายรุ่นของหน้าเว็บ: ไม่เปลี่ยน = เบราว์เซอร์ใช้ของเดิมได้เลย

rows = [",".join(str(b) for b in gz[i:i + 40]) for i in range(0, len(gz), 40)]
out = (
    "// ไฟล์นี้สร้างอัตโนมัติจาก web/index.html ด้วย tools/make_web_header.py (บีบอัด gzip)\n"
    "// อยากแก้หน้าเว็บ: แก้ web/index.html แล้วรันสคริปต์ใหม่ (อย่าแก้ไฟล์นี้ตรง ๆ)\n"
    "#pragma once\n"
    "#include <stdint.h>\n"
    "#include <pgmspace.h>\n"
    f'#define INDEX_ETAG "\\"{tag}\\""\n'
    f"constexpr uint32_t INDEX_GZ_LEN = {len(gz)};   // หน้าเว็บเต็ม {len(html)} ไบต์\n"
    "const uint8_t INDEX_GZ[] PROGMEM = {\n" + ",\n".join(rows) + "\n};\n"
)
dst = root / "Bord_2_WebServer" / "web_page.h"
dst.write_text(out, encoding="utf-8", newline="\n")
print(f"wrote {dst} ({len(html)} → {len(gz)} bytes, {tag})")