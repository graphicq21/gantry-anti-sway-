# -*- coding: utf-8 -*-
"""
ก๊อปโปรเจกต์ไปโฟลเดอร์สำหรับอัป GitHub แบบ "ตัดรหัสออก"
  - ลบชื่อ/รหัส Wi-Fi บ้าน (NET_SSID / NET_PASS ใน protocol.h) ทุกเวอร์ชัน
  - IP ของบอร์ดในวง Wi-Fi บ้าน → 192.168.1.x (เว้นเลขสมมติที่หน้า demo ใช้)
  - ข้ามวิดีโอ (.mp4 ฯลฯ), .env, ไฟล์กุญแจ, .claude/
  - เช็กซ้ำทุกไฟล์ (รวมข้างใน .docx) ว่าไม่มีรหัสหลุด ถ้าเจอ = หยุด ไม่ให้อัป

วิธีใช้ (อัปเดตขึ้น GitHub รอบถัดไป):
    python export_github.py
    cd gantry-anti-sway-github
    git add -A
    git commit -m "อัปเดต"
    git push

ไฟล์ในเครื่อง (โฟลเดอร์โปรเจกต์นี้) ไม่ถูกแก้เลย รหัส Wi-Fi ยังอยู่ครบ อัปโหลดบอร์ดได้ตามเดิม
สคริปต์นี้ไม่พิมพ์รหัสออกจอ บอกแค่จำนวนที่เจอ

โฟลเดอร์ gantry-anti-sway-github วางไว้ในโฟลเดอร์โปรเจกต์นี้ หรือข้าง ๆ กันก็ได้ (หาให้เอง)
"""
import os
import re
import shutil
import sys
import zipfile

SRC = os.path.dirname(os.path.abspath(__file__))
REPO_DIR = "gantry-anti-sway-github"

SKIP_DIRS = {".claude", ".git", "__pycache__", "build", ".pio"}
SKIP_EXT = {".mp4", ".mov", ".avi", ".mkv", ".pem", ".key", ".p12", ".pfx"}
SKIP_NAMES = {"settings.local.json", "credentials.json"}
TEXT_EXT = {".h", ".ino", ".md", ".py", ".html", ".js", ".css", ".json", ".txt", ".csv", ".ini", ".cpp", ".c"}

RE_DEF = re.compile(r'(#define\s+(NET_SSID|NET_PASS)\s+)"([^"]*)"')
# IP จริงในบ้าน → 192.168.1.x (.10 .23 .50 = เลขสมมติในหน้า demo / ตัวอย่างในโค้ด ไม่ต้องตัด)
RE_LAN = re.compile(r'\b192\.168\.1\.(?!(?:10|23|50)\b)\d{1,3}\b')

GITIGNORE = """# ห้ามอัปรหัส / ไฟล์ลับ
.env
.env.*
*.pem
*.key
settings.local.json
credentials.json
.claude/

# ไฟล์ใหญ่ / ไฟล์สร้างเอง
*.mp4
*.mov
*.avi
__pycache__/
build/
.pio/
"""


def is_clone(d):
    return os.path.exists(os.path.join(d, ".git"))


def find_dst():
    if len(sys.argv) > 1:
        dst = os.path.abspath(sys.argv[1])
    else:
        cand = [os.path.join(b, REPO_DIR) for b in (SRC, os.path.dirname(SRC))]
        dst = next((c for c in cand if is_clone(c)), None)
        if dst is None:
            sys.exit(f"ไม่เจอโฟลเดอร์ {REPO_DIR} (ที่มี .git) ทั้งในโฟลเดอร์โปรเจกต์และข้าง ๆ กัน"
                     " → ย้ายกลับมา หรือสั่ง python export_github.py <ที่อยู่โฟลเดอร์>")
    # ปลายทางจะถูกล้างก่อนก๊อป → ห้ามเป็นตัวโปรเจกต์เอง (เช่น เผลอรันสคริปต์ตัวที่อยู่ใน repo) หรือโฟลเดอร์ที่ครอบโปรเจกต์
    s, t = (os.path.normcase(os.path.realpath(x)) for x in (SRC, dst))
    if s == t or s.startswith(t.rstrip(os.sep) + os.sep):
        sys.exit("หยุด: ปลายทางคือโฟลเดอร์ต้นฉบับเอง ให้รัน export_github.py ตัวที่อยู่ในโฟลเดอร์โปรเจกต์")
    return dst


def skip_file(name):
    low = name.lower()
    if low in SKIP_NAMES or low == ".env" or low.startswith(".env."):
        return True
    return os.path.splitext(low)[1] in SKIP_EXT


def walk(root):
    for d, dirs, files in os.walk(root):
        # ข้ามโฟลเดอร์ที่เป็น git repo ซ้อนอยู่ข้างใน (เช่น gantry-anti-sway-github เอง) ไม่งั้นก๊อปตัวเองซ้อนกัน
        dirs[:] = [x for x in dirs if x not in SKIP_DIRS and not is_clone(os.path.join(d, x))]
        for f in files:
            if not skip_file(f):
                yield os.path.join(d, f)


def collect_secrets():
    s = set()
    for p in walk(SRC):
        if os.path.basename(p) == "protocol.h":
            with open(p, encoding="utf-8", errors="surrogateescape") as fh:
                for m in RE_DEF.finditer(fh.read()):
                    if m.group(3):
                        s.add((m.group(2), m.group(3)))
    return s


def main():
    if hasattr(sys.stdout, 'reconfigure'):          # คอนโซลบางตัว (Git Bash) ไม่ใช่ UTF-8 → พิมพ์ไทยแล้วพัง
        sys.stdout.reconfigure(encoding='utf-8', errors='replace')
        sys.stderr.reconfigure(encoding='utf-8', errors='replace')
    DST = find_dst()
    secrets = collect_secrets()
    vals = sorted({v for _, v in secrets}, key=len, reverse=True)
    print(f"เจอค่า Wi-Fi ที่ต้องตัด {len(secrets)} ค่า (ไม่แสดงค่า)")

    # ล้างของเก่าใน DST ยกเว้น .git
    os.makedirs(DST, exist_ok=True)
    for x in os.listdir(DST):
        if x == ".git":
            continue
        p = os.path.join(DST, x)
        shutil.rmtree(p) if os.path.isdir(p) else os.remove(p)

    n_files = n_red = 0
    for p in walk(SRC):
        rel = os.path.relpath(p, SRC)
        out = os.path.join(DST, rel)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        ext = os.path.splitext(p)[1].lower()
        if ext in TEXT_EXT:
            with open(p, "rb") as fh:
                t = fh.read().decode("utf-8", errors="surrogateescape")
            t0 = t
            if os.path.basename(p) == "protocol.h":
                t = RE_DEF.sub(lambda m: m.group(1) + '""  // ใส่ชื่อ/รหัส Wi-Fi ของคุณเอง (ตัดออกก่อนอัป GitHub)'
                               if m.group(3) else m.group(0), t)
            for v in vals:
                kind = "PASS" if ("NET_PASS", v) in secrets else "SSID"
                t = t.replace(v, f"<WIFI_{kind}>")
            t = RE_LAN.sub("192.168.1.x", t)
            if t != t0:
                n_red += 1
            with open(out, "wb") as fh:
                fh.write(t.encode("utf-8", errors="surrogateescape"))
        else:
            shutil.copy2(p, out)
        n_files += 1

    with open(os.path.join(DST, ".gitignore"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write(GITIGNORE)

    # ---- เช็กซ้ำ: ห้ามมีรหัสเหลือ ----
    bad = 0
    needles = [v.encode("utf-8") for v in vals]
    for d, dirs, files in os.walk(DST):
        dirs[:] = [x for x in dirs if x != ".git"]
        for f in files:
            p = os.path.join(d, f)
            blobs = [open(p, "rb").read()]
            if f.lower().endswith((".docx", ".xlsx", ".pptx")):
                try:
                    with zipfile.ZipFile(p) as z:
                        blobs += [z.read(i) for i in z.namelist()]
                except zipfile.BadZipFile:
                    pass
            if skip_file(f):
                print("!! ไฟล์ต้องห้ามหลุดมา:", os.path.relpath(p, DST))
                bad += 1
            if os.path.splitext(f)[1].lower() in TEXT_EXT and RE_LAN.search(blobs[0].decode("utf-8", errors="ignore")):
                print("!! เจอ IP ในบ้านใน:", os.path.relpath(p, DST))
                bad += 1
            for b in blobs:
                for nd in needles:
                    if nd in b:
                        print("!! เจอรหัสใน:", os.path.relpath(p, DST))
                        bad += 1
    print(f"ก๊อป {n_files} ไฟล์ · ตัดรหัสออก {n_red} ไฟล์ · ปลายทาง {DST}")
    if bad:
        print(f"ไม่ผ่าน: เจอปัญหา {bad} จุด ห้าม push")
        sys.exit(2)
    print("ผ่าน: ไม่มีรหัส Wi-Fi / IP ในบ้าน / ไฟล์ลับในโฟลเดอร์ปลายทาง")


if __name__ == "__main__":
    main()
