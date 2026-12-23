# จำลองการทดลองหลัก (Test_6 / protocol v6): วิ่งไป-กลับจนสุดราง N รอบ
#   off      = ปิดระบบ: trapezoid ธรรมดา (เหมือน Board1 โหมด open-loop)
#   ff2dof   = เปิดระบบแบบที่ใช้จริงใน Board1: โปรไฟล์ไม่ให้แกว่ง (planSwingFree) + feedback จาก (θ จริง − θ อ้างอิง)
#   fb_sharp = (ไว้เทียบในรายงาน) trapezoid ธรรมดา + feedback จาก θ ตรง ๆ แบบเวอร์ชันเก่า
#   fb_free  = (ไว้เทียบ) โปรไฟล์ไม่แกว่ง + feedback จาก θ ตรง ๆ
# สูตร gains() / plan_free() / sync_timing() ต้องตรงกับ computeGains / planSwingFree / startRun ใน Board1
# รัน: python tools/sim_shuttle.py
import math, sys, random
sys.stdout.reconfigure(encoding="utf-8")
G = 9.81; DT = 1/500; SPM = 160
SMIN, SMAX, MARG = -5.0, 330.0, 20.0
ALIM = 800.0; VCAP = 77.5; KPOS = 5.0
D2R = math.pi/180

def gains(L, z1=.5, w2=4, z2=1):
    w1 = math.sqrt(G/L); w2 = min(w2, .8*w1)
    return w2*w2, 2*z1*w2*w2/w1 + 2*z2*w2, 4*L*z1*z2*w1*w2, 2*L*z1*(w1*w1-w2*w2)/w1

class Biquad:
    def __init__(s, fc):
        k = math.tan(math.pi*fc*DT); q = 1/math.sqrt(2); n = 1/(1 + k/q + k*k)
        s.b0 = k*k*n; s.b1 = 2*s.b0; s.b2 = s.b0; s.a1 = 2*(k*k - 1)*n; s.a2 = (1 - k/q + k*k)*n; s.z1 = s.z2 = 0
    def __call__(s, x):
        y = s.b0*x + s.z1; s.z1 = s.b1*x - s.a1*y + s.z2; s.z2 = s.b2*x - s.a2*y; return y

class Trap:
    def plan(s, fr, to, vmax, amax):
        s.x0 = fr; D = to - fr; s.s = 1 if D >= 0 else -1; s.d = abs(D)
        s.a = max(amax, 1); vmax = max(vmax, 1)
        if s.d < vmax*vmax/s.a: s.vp = math.sqrt(s.d*s.a); s.ta = s.vp/s.a; s.tc = 0
        else: s.vp = vmax; s.ta = vmax/s.a; s.tc = (s.d - vmax*vmax/s.a)/vmax
        s.T = 2*s.ta + s.tc; return s
    def ev(s, t):
        if t <= 0: px = pv = pa = 0
        elif t < s.ta: px = .5*s.a*t*t; pv = s.a*t; pa = s.a
        elif t < s.ta + s.tc: px = .5*s.a*s.ta**2 + s.vp*(t - s.ta); pv = s.vp; pa = 0
        elif t < s.T: td = s.T - t; px = s.d - .5*s.a*td*td; pv = s.a*td; pa = -s.a
        else: px = s.d; pv = pa = 0
        return s.x0 + s.s*px, s.s*pv, s.s*pa
    def target(s): return s.x0 + s.s*s.d

def plan_free(fr, to, vmax, amax, Tp, nmin=1):
    d = abs(to - fr)
    for n in range(nmin, 21):
        ta = n*Tp; v = vmax
        if v*ta > d: v = d/ta
        a = v/ta
        if a <= amax: return Trap().plan(fr, to, v, a)
    return Trap().plan(fr, to, vmax, amax)

class Rig:
    def __init__(s, Lreal, Lcfg, kmeas=1.0, damp=0.1, x0=15.0, seed=1):
        random.seed(seed)
        s.L = Lreal; s.wc = math.sqrt(G/Lcfg); s.k = kmeas; s.damp = damp
        s.x = x0; s.v = 0.0; s.th = 0.0; s.om = 0.0
        s.lp = Biquad(4.0); s.gy = 0.0; s.thm = 0.0; s.omf = 0.0; s.amp = 0.0; s.soft = False
    def sense(s, tau):
        meas = s.k*math.degrees(s.om) + random.gauss(0, 0.3)
        s.gy += (meas - s.gy)*(1 - math.exp(-2*math.pi*44*DT))
        s.omf = s.lp(s.gy)
        s.thm += s.omf*DT; s.thm -= s.thm*DT/tau
        s.amp = math.hypot(s.thm, s.omf/s.wc)
    def drive(s, vn):
        vn = max(-VCAP, min(VCAP, vn))
        dp, dn = SMAX - s.x, s.x - SMIN
        vp = math.sqrt(2*ALIM*dp) if dp > 0 else 0; vq = math.sqrt(2*ALIM*dn) if dn > 0 else 0
        if vn > vp: vn = vp; s.soft = True
        if vn < -vq: vn = -vq; s.soft = True
        acc = (vn - s.v)/DT; s.v = vn
        for _ in range(4):
            h = DT/4
            thdd = (-G*math.sin(s.th) - acc/1000*math.cos(s.th))/s.L - s.damp*s.om
            s.om += thdd*h; s.th += s.om*h
        s.x += s.v*DT
        s.x = round(s.x*SPM)/SPM
    def true_amp(s):
        E = 0.5*s.L*s.L*s.om*s.om + G*s.L*(1 - math.cos(s.th))
        return math.degrees(math.acos(max(-1, min(1, 1 - E/(G*s.L)))))

def sync_timing(d, vuser, a, Tp, dwell_user):
    vuser = min(vuser, 0.9*VCAP)                      # SHUTTLE_V_HEADROOM
    k = max(0, math.ceil(d/(vuser*Tp) - 0.5 - 1e-9))
    v = d/((k + 0.5)*Tp)
    ta = v/a
    j = max(1, round((dwell_user + ta)/Tp))
    return v, j*Tp - ta

def shuttle(kind, Lreal=0.275, Lcfg=0.275, kmeas=1.0, trips=2, vuser=70, a=ALIM, dwell=1.0,
            sync=True, g=(.5, 4, 1), thr=1.0, hold=1.0, tout=60.0, nfree=1, damp=0.1):
    A, B = SMIN + MARG, SMAX - MARG
    Tp = 2*math.pi*math.sqrt(Lcfg/G)
    v, D = sync_timing(B - A, vuser, a, Tp, dwell) if sync else (vuser, dwell)
    r = Rig(Lreal, Lcfg, kmeas, damp, A)
    K1, K2, K3, K4 = gains(Lcfg, *g)
    w2c = G/Lcfg
    lpr = Biquad(4.0); thr_r = 0.0; omr = 0.0; omrf = 0.0; thrm = 0.0     # แบบจำลองลูกตุ้มอ้างอิง (θr)
    legs = []
    pos = A
    for i in range(2*trips):
        to = B if pos == A else A
        legs.append((pos, to)); pos = to
    t = 0.0; li = 0; phase = 0; tl = 0.0
    def mk(fr, to):
        if kind == 'off' or kind == 'fb_sharp': return Trap().plan(fr, to, v, a)
        return plan_free(fr, to, v, a, Tp, nfree)
    p = mk(*legs[0])
    mmove = 0; mdwell = 0; mafter = 0; over = 0; lastbad = None; settle = None; tend = None
    while True:
        r.sense(2.0)
        if li < len(legs):
            if phase == 0: xr, vr, ar = p.ev(tl)
            else: xr, vr, ar = p.target(), 0, 0
        else:
            xr, vr, ar = p.target(), 0, 0
        # ลูกตุ้มอ้างอิง: θr'' = -(g/L)θr - ar/L  (เรเดียน) แล้วผ่าน LPF + leaky เหมือนค่าที่วัด
        omr += (-w2c*thr_r - ar/1000/Lcfg)*DT; thr_r += omr*DT
        omrf = lpr(math.degrees(omr)); thrm += omrf*DT; thrm -= thrm*DT/2.0
        if kind == 'off':
            r.drive(vr + KPOS*(xr - r.x))
        else:
            if kind == 'ff2dof': eth, eom = r.thm - thrm, r.omf - omrf
            else: eth, eom = r.thm, r.omf
            acc = ar + K1*(xr - r.x) + K2*(vr - r.v) + K3*eth*D2R*1000 + K4*eom*D2R*1000
            acc = max(-ALIM, min(ALIM, acc))
            r.drive(r.v + acc*DT)
        t += DT; tl += DT
        ov = max(r.x - B, A - r.x); over = max(over, ov)
        if li < len(legs):
            mmove = max(mmove, abs(r.thm))
            if phase == 1: mdwell = max(mdwell, abs(r.thm))
            if phase == 0 and tl >= p.T:
                phase = 1; tl = 0.0
                if li == len(legs) - 1: li += 1; tend = t; lastbad = t
            elif phase == 1 and tl >= D:
                li += 1; phase = 0; tl = 0.0; p = mk(*legs[li])
        else:
            mafter = max(mafter, abs(r.thm))
            ok = r.amp < thr and abs(r.v) < 5
            if not ok: lastbad = t
            if t - lastbad >= hold: settle = lastbad - tend; break
            if t - tend > tout: break
    return dict(v=v, D=D, move=mmove, dwell=mdwell, after=mafter, settle=settle, tshut=tend, over=over,
                soft=r.soft, trueamp=r.true_amp(), tot=(tend + settle) if settle is not None else None)

def show(lbl, d):
    st = f"นิ่ง {d['settle']:.2f}s" if d['settle'] is not None else "ไม่นิ่ง(60s)"
    tot = f"{d['tot']:.1f}s" if d['tot'] else '-'
    print(f"  {lbl:<34} v{d['v']:.1f} จอด{d['D']:.2f}s | θmaxวิ่ง {d['move']:5.2f}° จอดปลาย {d['dwell']:5.2f}° หลังจบ {d['after']:5.2f}° {st:<12} วิ่ง {d['tshut']:.1f}s รวม {tot:<6} เลย {d['over']:+.1f}mm {'แตะขอบ!' if d['soft'] else ''}")

if __name__ == "__main__":
    print("== L 0.275 ถูกต้อง, MPU วัดเต็ม, 2 รอบไป-กลับ")
    for kind in ('off', 'fb_sharp', 'fb_free', 'ff2dof'):
        show(kind, shuttle(kind))
    print("== ไม่เข้าจังหวะ (v 70 จอด 1 s)")
    for kind in ('off', 'ff2dof'):
        show(kind, shuttle(kind, sync=False))
    print("== gain ผู้ใช้ (0.15, 1, 0.8)")
    for kind in ('fb_sharp', 'fb_free', 'ff2dof'):
        show(kind, shuttle(kind, g=(.15, 1, .8)))
    print("== L จริงยาวกว่าที่ตั้ง 15% (0.316)")
    for kind in ('off', 'fb_free', 'ff2dof'):
        show(kind, shuttle(kind, Lreal=0.316))
    print("== L จริงสั้นกว่า 15% (0.234)")
    for kind in ('off', 'fb_free', 'ff2dof'):
        show(kind, shuttle(kind, Lreal=0.234))
    print("== MPU วัดได้ 60%")
    for kind in ('off', 'fb_free', 'ff2dof'):
        show(kind, shuttle(kind, kmeas=0.6))
    print("== nfree=2 (เร่งยาว 2 คาบ)")
    for kind in ('fb_free', 'ff2dof'):
        show(kind, shuttle(kind, nfree=2))
    print("== 1 / 3 รอบ")
    for tr in (1, 3):
        for kind in ('off', 'ff2dof'):
            show(f"{kind} x{tr}", shuttle(kind, trips=tr))
