import socket, subprocess, time, random, os, sys, threading

PORT = 6700
BIN = sys.argv[1]
LOG = "/tmp/asan_out.txt"
random.seed(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
srv = subprocess.Popen([BIN, str(PORT), "pw"], stdout=open(LOG, "w"), stderr=subprocess.STDOUT)
time.sleep(1)

def conn():
    s = socket.create_connection(("127.0.0.1", PORT), timeout=2)
    return s

def reg(s, nick, pw="pw"):
    s.sendall(f"PASS {pw}\r\nNICK {nick}\r\nUSER {nick} 0 * :{nick}\r\n".encode())

def drain(s, t=0.2):
    data = b""
    try:
        s.settimeout(t)
        while True:
            d = s.recv(65536)
            if not d:
                return data, True
            data += d
    except socket.timeout:
        return data, False
    except OSError:
        return data, True

def alive():
    try:
        s = conn(); reg(s, "a%d" % random.randint(0, 9999999)); d, _ = drain(s, 0.4); s.close()
        return b" 004 " in d
    except Exception as e:
        return False

fails = []
def check(name):
    ok = srv.poll() is None and alive()
    print(("OK   " if ok else "FAIL ") + name)
    if not ok:
        fails.append(name)

CMDS = ["PASS", "NICK", "USER", "JOIN", "PART", "PRIVMSG", "NOTICE", "TOPIC", "INVITE", "KICK", "MODE", "QUIT", "PING", "PONG", "CAP", "WHO", "", "  ", ":", ":x", "\x00", "\xff\xfe"]
CHANS = ["#a", "#b", "#a,#b", "#", "&x", "a", ",", ",,", "#a,", "", "#" + "x" * 500]
NICKS = ["u1", "u2", "u3", "nobody", "", "*", "#a", "a b", "x" * 300]
ARGS = ["+o", "-o", "+i", "-i", "+t", "-t", "+k", "-k", "+l", "-l", "+kl", "+z", "+", "-", "+o+o", ":", "0", "-5", "99999999999999", "abc", "+l 0", "+l -3"]

def rnd_line():
    c = random.choice(CMDS)
    parts = [c]
    for _ in range(random.randint(0, 4)):
        parts.append(random.choice([random.choice(CHANS), random.choice(NICKS), random.choice(ARGS), ":" + random.choice(["", "hi there", "x" * 200])]))
    return " ".join(parts)

# 1: registro basico y errores
s = conn(); s.sendall(b"PASS bad\r\nNICK x\r\nUSER x 0 * :x\r\nJOIN #a\r\n"); drain(s); s.close(); check("pass incorrecta")
s = conn(); s.close(); check("conectar y cerrar sin enviar")
s = conn(); s.sendall(b"NICK"); s.close(); check("linea parcial y cierre")
s = conn(); s.sendall(b"\r\n\r\n\n\n  \r\n"); drain(s); s.close(); check("lineas vacias")
s = conn(); s.sendall(os.urandom(5000)); drain(s); s.close(); check("bytes aleatorios")
s = conn(); s.sendall(b"A" * 200000); drain(s); s.close(); check("linea de 200KB sin salto")
s = conn(); s.sendall((b"PRIVMSG #a :" + b"B" * 100000 + b"\r\n")); drain(s); s.close(); check("linea de 100KB")
s = conn(); s.sendall(b"PASS pw\r\nNICK \r\nNICK :\r\nUSER\r\nUSER a\r\nUSER a b c\r\nUSER :\r\n"); drain(s); s.close(); check("USER/NICK vacios")
s = conn(); s.sendall(b"PASS :\r\nPASS  \r\nPASS pw extra\r\nQUIT\r\n"); drain(s); s.close(); check("PASS raros y QUIT sin registrar")
s = conn(); reg(s, "q1"); s.sendall(b"QUIT\r\nQUIT\r\nPING\r\n"); drain(s); s.close(); check("QUIT repetido")

# 2: multiples clientes con canales, desconexiones abruptas
cl = []
for i in range(1, 6):
    s = conn(); reg(s, "u%d" % i); cl.append(s)
time.sleep(0.2)
for s in cl:
    s.sendall(b"JOIN #a,#b\r\nJOIN #a\r\nMODE #a +o u2\r\n")
time.sleep(0.2)
cl[0].sendall(b"KICK #a u0\r\nKICK #a u1\r\nKICK #a u1\r\nPART #a\r\nPART #a\r\nTOPIC #a :t\r\nNICK u1\r\nNICK u9\r\n")
cl[1].close(); cl[2].shutdown(socket.SHUT_WR)
time.sleep(0.3)
for s in cl[3:]:
    s.sendall(b"PRIVMSG #a :hola\r\nPRIVMSG u1 :x\r\nPRIVMSG u9 :x\r\nINVITE u9 #a\r\nQUIT :x\r\n")
time.sleep(0.3)
for s in cl:
    try: s.close()
    except: pass
check("varios clientes, kick propio, cierres abruptos")

# 3: kick/part/quit con canal que queda vacio y se reutiliza
for _ in range(20):
    a = conn(); reg(a, "r1"); b = conn(); reg(b, "r2")
    time.sleep(0.05)
    a.sendall(b"JOIN #r\r\n"); b.sendall(b"JOIN #r\r\nMODE #r +k kk\r\n"); a.sendall(b"KICK #r r1\r\nKICK #r r2\r\nJOIN #r\r\nPART #r\r\n")
    a.close(); b.close(); time.sleep(0.05)
check("canales vacios y reuso (20 iter)")

# 4: invite/limit/key flujos
a = conn(); reg(a, "ow"); a.sendall(b"JOIN #p\r\nMODE #p +ikl pw 1\r\n")
time.sleep(0.2)
b = conn(); reg(b, "gs"); b.sendall(b"JOIN #p\r\nJOIN #p pw\r\n"); a.sendall(b"INVITE gs #p\r\n"); time.sleep(0.2); b.sendall(b"JOIN #p pw\r\n"); time.sleep(0.2)
a.sendall(b"MODE #p -ikl\r\nMODE #p +o gs\r\nMODE #p -o ow\r\nKICK #p ow\r\n"); time.sleep(0.2)
a.close(); b.close(); check("flujo invite/key/limit/kick")

# 5: cliente congelado + inundacion
fz = conn(); reg(fz, "fz"); fz.sendall(b"JOIN #fl\r\n"); time.sleep(0.2)
fl = conn(); reg(fl, "fl2"); fl.sendall(b"JOIN #fl\r\n")
time.sleep(0.2)
msg = b"".join(b"PRIVMSG #fl :" + b"z" * 400 + b"\r\n" for _ in range(20000))
try:
    fl.settimeout(5); fl.sendall(msg)
except Exception as e:
    print("flood send exc", e)
check("cliente congelado + 8MB de inundacion")
fz.close(); fl.close()
check("cierre del congelado tras inundacion")

# 6: muchos clientes simultaneos
many = []
for i in range(300):
    try:
        s = conn(); reg(s, "m%d" % i); s.sendall(b"JOIN #many\r\n"); many.append(s)
    except Exception as e:
        print("conn fail", i, e); break
print("conectados:", len(many))
for s in many[::2]: s.close()
time.sleep(0.5)
for s in many[1::2]:
    try: s.sendall(b"PRIVMSG #many :hi\r\n")
    except: pass
time.sleep(0.5)
for s in many[1::2]:
    try: s.close()
    except: pass
check("300 clientes simultaneos")

# 7: fuzz aleatorio con varios clientes registrados
for rnd in range(30):
    socks = []
    for i in range(1, 4):
        s = conn(); reg(s, "u%d" % i); socks.append(s)
    time.sleep(0.05)
    for _ in range(150):
        s = random.choice(socks)
        try:
            line = rnd_line()
            s.sendall(line.encode("latin1") + random.choice([b"\r\n", b"\n", b"\r\n\r\n"]))
        except Exception:
            pass
        if random.random() < 0.03:
            try: random.choice(socks).close()
            except: pass
    for s in socks:
        drain(s, 0.02)
        try: s.close()
        except: pass
    if srv.poll() is not None:
        break
    time.sleep(0.1)
check("fuzz aleatorio (30 rondas x 150 comandos)")

# 8: fuzz sin registrar
for rnd in range(20):
    s = conn()
    for _ in range(100):
        try: s.sendall(rnd_line().encode("latin1") + b"\r\n")
        except: break
    s.close()
check("fuzz sin registrar")

# 9: segmentacion byte a byte
s = conn()
for ch in "PASS pw\r\nNICK seg\r\nUSER seg 0 * :seg\r\nJOIN #seg\r\n":
    s.sendall(ch.encode()); time.sleep(0.005)
d, _ = drain(s, 0.4); print("segmentado recibe 004:", b" 004 " in d); s.close(); check("comandos byte a byte")

srv.terminate()
try: srv.wait(timeout=5)
except Exception: srv.kill()
out = open(LOG).read()
bad = [l for l in out.splitlines() if "ERROR" in l and "Sanitizer" in l or "runtime error" in l]
print("\nFALLOS:", fails if fails else "ninguno")
print("ASAN/UBSAN:", bad[:5] if bad else "limpio")
print("servidor exit code:", srv.returncode)
