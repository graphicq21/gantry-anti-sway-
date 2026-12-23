# ก๊อปไฟล์ที่ 2 บอร์ดใช้ร่วมกัน จาก Bord_1_Contoll/ ไปทับ Bord_2_WebServer/ ให้เหมือนกันเป๊ะ
# ใช้ทุกครั้งที่แก้ protocol.h หรือ netlink.h:  python tools/sync_protocol.py
import pathlib, shutil, sys

sys.stdout.reconfigure(encoding="utf-8")
root = pathlib.Path(__file__).resolve().parent.parent
for name in ("protocol.h", "netlink.h"):
    src = root / "Bord_1_Contoll" / name
    shutil.copyfile(src, root / "Bord_2_WebServer" / name)
    print(f"copied {name} → Bord_2_WebServer/ ({src.stat().st_size} bytes)")