# ก๊อป Bord_1_Contoll/protocol.h ไปทับ Bord_2_WebServer/protocol.h ให้เหมือนกันเป๊ะ
# ใช้ทุกครั้งที่แก้ protocol.h:  python tools/sync_protocol.py
import pathlib, shutil, sys

sys.stdout.reconfigure(encoding="utf-8")
root = pathlib.Path(__file__).resolve().parent.parent
src = root / "Bord_1_Contoll" / "protocol.h"
dst = root / "Bord_2_WebServer" / "protocol.h"
shutil.copyfile(src, dst)
print(f"copied {src.name} → {dst.parent.name}/ ({src.stat().st_size} bytes)")
