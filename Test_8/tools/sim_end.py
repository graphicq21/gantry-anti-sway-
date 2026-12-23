# จำลองลูกตุ้ม + รถ (ไม่ต้องมีบอร์ด) ใช้เช็กสูตรควบคุมก่อนแก้เฟิร์มแวร์
#   - closed-loop วิ่ง 0→280 mm: มุมแกว่ง และรถเลยเป้ากี่ mm (เลยเป็นที่มาของ end_margin 20 mm)
#   - swing-free return 280→0: แกว่งค้างกี่องศา เทียบกับ jog ธรรมดา
# รัน:  python tools/sim_end.py
# สูตร gains() / swing_free() ต้องตรงกับใน Bord_1_Contoll.ino (computeGains / planSwingFree)
import math, sys
sys.stdout.reconfigure(encoding="utf-8")
G = 9.81
DT = 1/500

def plan(x0, x1, vmax, amax):
    d = abs(x1-x0); s = 1 if x1 >= x0 else -1
    if d < vmax*vmax/amax: vp = math.sqrt(d*amax); ta = vp/amax; tc = 0
    else: vp = vmax; ta = vmax/amax; tc = (d - vmax*vmax/amax)/vmax
    return dict(x0=x0, d=d, s=s, vp=vp, a=amax, ta=ta, tc=tc, T=2*ta+tc)

def ev(P, t):
    a = P['a']; ta = P['ta']; tc = P['tc']; T = P['T']; d = P['d']; vp = P['vp']
    if t <= 0: px = pv = pa = 0
    elif t < ta: px = .5*a*t*t; pv = a*t; pa = a
    elif t < ta+tc: px = .5*a*ta*ta + vp*(t-ta); pv = vp; pa = 0
    elif t < T: td = T-t; px = d - .5*a*td*td; pv = a*td; pa = -a
    else: px = d; pv = 0; pa = 0
    return P['x0'] + P['s']*px, P['s']*pv, P['s']*pa

def swing_free(x0, x1, vmax, amax, Tp):
    d = abs(x1-x0)
    for n in range(1, 21):
        ta = n*Tp; v = vmax
        if v*ta > d: v = d/ta
        a = v/ta
        if a <= amax: return plan(x0, x1, v, a)
    return plan(x0, x1, vmax, amax)

def gains(L, z1=.5, w2=4, z2=1):
    w1 = math.sqrt(G/L); w2 = min(w2, .8*w1)
    return w2*w2, 2*z1*w2*w2/w1 + 2*z2*w2, 4*L*z1*z2*w1*w2, 2*L*z1*(w1*w1-w2*w2)/w1

def run(L, P, closed, alim=4000, smax=1e9, tend=12, th0=0.0):
    k1, k2, k3, k4 = gains(L)
    x = P['x0']; v = 0; th = th0; om = 0; a = 0
    maxth_move = 0; over = 0; tgt = P['x0'] + P['s']*P['d']; res_after = 0
    t = 0
    while t < tend:
        xr, vr, ar = ev(P, t)
        if closed:
            acc = ar + k1*(xr-x) + k2*(vr-v) + k3*th*1000 + k4*om*1000
            acc = max(-alim, min(alim, acc)); vn = v + acc*DT
        else:
            vn = vr + 5*(xr-x)
        dp = smax - x
        vn = min(vn, math.sqrt(2*alim*dp) if dp > 0 else 0)
        a = (vn - v)/DT; v = vn
        for _ in range(5):
            h = DT/5
            thdd = (-G*math.sin(th) - a/1000*math.cos(th))/L - .02*om
            om += thdd*h; th += om*h
        x += v*DT; t += DT
        if t <= P['T']: maxth_move = max(maxth_move, abs(math.degrees(th)))
        else: res_after = max(res_after, abs(math.degrees(th)))
        over = max(over, P['s']*(x - tgt))
    return maxth_move, res_after, over

print("closed-loop overshoot past target (mm), dist 280")
for rope in (150, 200, 250):
    L = (rope+20)/1000
    for v, a in ((60, 500), (80, 800), (100, 1000), (150, 1500)):
        P = plan(0, 280, v, a)
        mo, ra, ov = run(L, P, False)
        mc, rc, oc = run(L, P, True)
        print(f"rope {rope} v {v} a {a}: open th {mo:.2f}/{ra:.2f}  closed th {mc:.2f}/{rc:.2f} overshoot {oc:.1f} mm")

print("\nswing-free return 280 -> 0 (residual deg)")
for rope in (150, 200, 250):
    L = (rope+20)/1000; Tp = 2*math.pi*math.sqrt(L/G)
    for v in (60, 80, 150):
        P = swing_free(280, 0, v, 800, Tp)
        _, ra, _ = run(L, P, False, tend=P['T']+5)
        Pn = plan(280, 0, v, 600)
        _, rn, _ = run(L, Pn, False, tend=Pn['T']+5)
        print(f"rope {rope} v {v}: swing-free T={P['T']:.2f}s residual {ra:.2f}°  | plain jog T={Pn['T']:.2f}s residual {rn:.2f}°")
