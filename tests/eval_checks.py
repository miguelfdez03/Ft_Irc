#!/usr/bin/env python3
"""Simulacro de la hoja de evaluación 42 (ft_irc) con sockets crudos.

Uso:  python3 tests/eval_checks.py [ruta_binario]     (por defecto ./ircserv)
Arranca el servidor en un puerto libre, ejecuta las comprobaciones y devuelve
código 0 si todo pasa.
"""
import socket, struct, subprocess, sys, time

BIN = sys.argv[1] if len(sys.argv) > 1 else "./ircserv"
PORT = 6790
PW = "pw"
srv = subprocess.Popen([BIN, str(PORT), PW], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
time.sleep(1)

results = []


def check(name, cond, extra=""):
    results.append(bool(cond))
    print(("OK   " if cond else "FAIL ") + name + ("" if cond else "   -> " + extra))


class C:
    def __init__(self, nick=None, register=True, pw=PW):
        self.s = socket.create_connection(("127.0.0.1", PORT), timeout=2)
        self.buf = b""
        self.nick = nick
        if nick and register:
            self.send("PASS %s\r\nNICK %s\r\nUSER %s 0 * :%s\r\n" % (pw, nick, nick, nick))

    def send(self, data):
        self.s.sendall(data.encode() if isinstance(data, str) else data)

    def read(self, t=0.35):
        self.s.settimeout(t)
        try:
            while True:
                d = self.s.recv(65536)
                if not d:
                    break
                self.buf += d
        except (socket.timeout, OSError):
            pass
        out, self.buf = self.buf.decode(errors="replace"), b""
        return out

    def cmd(self, line, t=0.3):
        self.send(line + "\r\n")
        return self.read(t)

    def rst(self):  # equivalente a kill -9 del cliente (RST)
        self.s.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii", 1, 0))
        self.s.close()

    def close(self):
        try:
            self.s.close()
        except OSError:
            pass


def alive():
    c = C("alv%d" % (time.time() * 1000 % 100000))
    ok = " 004 " in c.read(0.5)
    c.close()
    return ok and srv.poll() is None


# ── 1. Handshake estilo irssi / HexChat ──────────────────────────────────────
c = C(register=False)
c.send("CAP LS 302\r\nPASS pw\r\nNICK irs\r\nUSER irs 0 * :Irssi User\r\nCAP END\r\n")
r = c.read(0.6)
check("irssi: CAP LS 302 responde", "CAP * LS" in r, r)
check("irssi: 001 002 003 004 con nick",
      all((" 00%d irs " % i) in r for i in (1, 2, 3, 4)), r)
r = c.cmd("MODE irs +i")           # modo de usuario: no debe romper nada
r = c.cmd("JOIN #t", 0.5)
check("JOIN: 353 con @ y 366", " 353 irs = #t :@irs" in r and " 366 irs #t " in r, r)
r = c.cmd("MODE #t")
check("MODE #t sin modos responde 324 con '+'", " 324 irs #t +" in r, r)
r = c.cmd("MODE #t b")
check("MODE #t b responde 368", " 368 irs #t " in r, r)
r = c.cmd("WHO #t")
check("WHO responde 315", " 315 irs #t " in r, r)
r = c.cmd("PING lag123")
check("PING -> PONG con token", "PONG ft_irc :lag123" in r, r)
c.close()

# ── 2. Contraseña ────────────────────────────────────────────────────────────
c = C("bad", pw="mala")
r = c.read(0.5)
check("PASS incorrecta -> 464 y sin bienvenida", " 464 " in r and " 001 " not in r, r)
r = c.cmd("JOIN #x")
check("sin registrar: JOIN -> 451", " 451 " in r, r)
c.close()

# ── 3. Comandos partidos (nc + Ctrl+D) ───────────────────────────────────────
c = C(register=False)
for chunk in ["PA", "SS p", "w\r", "\nNICK par", "t\r\nUSER p 0 *", " :P\r\n"]:
    c.send(chunk)
    time.sleep(0.1)
r = c.read(0.5)
check("comandos fragmentados se reensamblan (001)", " 001 part " in r, r)
c.close()

# ── 4. Mensajería ────────────────────────────────────────────────────────────
a, b, d = C("ana"), C("bob"), C("cat")
for x in (a, b, d): x.read(0.5)
a.cmd("JOIN #m"); b.cmd("JOIN #m"); d.cmd("JOIN #m")
a.read(); b.read(); d.read()
a.send("PRIVMSG #m :hola canal\r\n")
rb, rd, ra = b.read(), d.read(), a.read(0.2)
check("PRIVMSG a canal llega a los demás", "PRIVMSG #m :hola canal" in rb and "PRIVMSG #m :hola canal" in rd, rb + rd)
check("PRIVMSG a canal NO se devuelve al emisor", "hola canal" not in ra, ra)
a.send("PRIVMSG bob :privado\r\n")
check("PRIVMSG privado llega", "PRIVMSG bob :privado" in b.read(), "")
r = a.cmd("PRIVMSG nadie :x")
check("PRIVMSG a nick inexistente -> 401", " 401 ana nadie" in r, r)
r = a.cmd("PRIVMSG #nope :x")
check("PRIVMSG a canal inexistente -> 403", " 403 ana #nope" in r, r)
a.send("NOTICE #m :aviso\r\n")
check("NOTICE llega al canal", "NOTICE #m :aviso" in b.read(), "")

# ── 5. Operadores: permisos ──────────────────────────────────────────────────
r = b.cmd("KICK #m cat")
check("KICK por no operador -> 482", " 482 bob #m" in r, r)
r = b.cmd("MODE #m +i")
check("MODE por no operador -> 482", " 482 bob #m" in r, r)
r = a.cmd("MODE #m +t")
b.read(); d.read()
r = b.cmd("TOPIC #m :nuevo")
check("TOPIC con +t por no operador -> 482", " 482 bob #m" in r, r)
a.cmd("MODE #m -t"); b.read(); d.read()
b.send("TOPIC #m :libre\r\n")
check("TOPIC con -t por cualquiera funciona", "TOPIC #m :libre" in a.read(), "")
r = a.cmd("TOPIC #m")
check("TOPIC consulta -> 332", " 332 ana #m :libre" in r, r)

# +i / INVITE
a.cmd("MODE #m +i"); b.read(); d.read()
e = C("eve"); e.read(0.5)
r = e.cmd("JOIN #m")
check("JOIN en +i sin invitación -> 473", " 473 eve #m" in r, r)
r = b.cmd("INVITE eve #m")
check("INVITE por no operador en +i -> 482", " 482 bob #m" in r, r)
r = a.cmd("INVITE eve #m")
check("INVITE por operador -> 341", " 341 ana eve #m" in r, r)
r = e.read()
check("el invitado recibe INVITE", "INVITE eve" in r, r)
r = e.cmd("JOIN #m", 0.5)
check("el invitado ya puede entrar", " 366 eve #m" in r, r)
a.cmd("MODE #m -i"); b.read(); d.read(); e.read()

# +k
a.cmd("MODE #m +k clave"); b.read(); d.read(); e.read()
f = C("fay"); f.read(0.5)
check("JOIN sin clave en +k -> 475", " 475 fay #m" in f.cmd("JOIN #m"), "")
check("JOIN con clave mala -> 475", " 475 fay #m" in f.cmd("JOIN #m mala"), "")
r = f.cmd("JOIN #m clave", 0.5)
check("JOIN con clave correcta entra", " 366 fay #m" in r, r)
a.read(); b.read(); d.read(); e.read(); f.read()
a.cmd("MODE #m -k"); f.cmd("PART #m"); a.read(); b.read(); d.read(); e.read()
r = f.cmd("JOIN #m", 0.5)
check("-k retira la clave", " 366 fay #m" in r, r)
f.cmd("PART #m"); a.read(); b.read(); d.read(); e.read()

# +l
a.cmd("MODE #m +l 4"); b.read(); d.read(); e.read()
r = f.cmd("JOIN #m")
check("JOIN sobre el límite (+l) -> 471", " 471 fay #m" in r, r)
a.cmd("MODE #m -l"); b.read(); d.read(); e.read()

# +o
r = a.cmd("MODE #m +o bob")
check("MODE +o se anuncia", "MODE #m +o bob" in r, r)
b.read(); d.read(); e.read()
r = b.cmd("MODE #m +t")
check("el nuevo operador puede usar MODE", "MODE #m +t" in r, r)
a.cmd("MODE #m -o bob"); b.read(); d.read(); e.read()
r = b.cmd("MODE #m -t")
check("-o retira el privilegio", " 482 bob #m" in r, r)

# errores de MODE
r = a.cmd("MODE #m +o")
check("MODE +o sin nick -> 461", " 461 ana MODE" in r, r)
r = a.cmd("MODE #m +o nadie")
check("MODE +o nick inexistente -> 401", " 401 ana nadie" in r, r)
r = a.cmd("MODE #m +l abc")
check("MODE +l abc -> 696", " 696 ana #m l abc" in r, r)
r = a.cmd("MODE #m +z")
check("MODE modo desconocido -> 472", " 472 ana z" in r, r)
r = a.cmd("MODE #m +k")
check("MODE +k sin clave -> 461", " 461 ana MODE" in r, r)
r = a.cmd("MODE #m +itk secret")
check("MODE +itk secret encadenado", "MODE #m +itk secret" in r, r)
r = a.cmd("MODE #m")
check("MODE consulta con parámetros -> +itk secret", " 324 ana #m +itk secret" in r, r)
a.cmd("MODE #m -itk"); b.read(); d.read(); e.read()

# KICK
r = a.cmd("KICK #m cat :fuera")
check("KICK por operador se anuncia", "KICK #m cat :fuera" in r, r)
d.read()
a.send("PRIVMSG #m :solo quedan otros\r\n")
check("el expulsado ya no recibe mensajes", "solo quedan" not in d.read(), "")
check("los demás sí", "solo quedan" in b.read(), "")
r = d.cmd("PRIVMSG #m :hola?")
check("el expulsado no puede escribir -> 404", " 404 cat #m" in r, r)
r = a.cmd("KICK #m nadie")
check("KICK a quien no está -> 441", " 441 ana nadie #m" in r, r)
r = a.cmd("KICK")
check("KICK sin parámetros -> 461", " 461 ana KICK" in r, r)

# ── 6. NICK / PART / QUIT ────────────────────────────────────────────────────
r = a.cmd("NICK ana")
check("NICK al mismo nick: sin eco", r.strip() == "", r)
r = a.cmd("NICK bob")
check("NICK en uso -> 433", " 433 ana bob" in r, r)
r = a.cmd("NICK 1malo")
check("NICK inválido -> 432", " 432 ana 1malo" in r, r)
r = a.cmd("NICK ana2")
check("NICK nuevo: confirmación", ":ana!ana@127.0.0.1 NICK :ana2" in r, r)
check("NICK nuevo: lo ven los del canal", "NICK :ana2" in b.read(), "")
r = a.cmd("PART #m")
check("PART sin motivo: sin ':motivo' inventado", "PART #m\r\n" in r, repr(r))
b.read()
r = a.cmd("PART #m")
check("PART sin estar -> 442", " 442 ana2 #m" in r, r)
b.send("QUIT :adiós\r\n")
rb = b.read(0.4)
check("QUIT: ERROR Closing Link", "ERROR :Closing Link" in rb, rb)
check("QUIT: lo ven los del canal", "QUIT :adiós" in e.read(), "")

# ── 7. Cliente congelado (Ctrl+Z) y caída abrupta (kill -9) ──────────────────
z = C("zed"); z.read(0.5); z.cmd("JOIN #z")
fl = C("flo"); fl.read(0.5); fl.cmd("JOIN #z")
payload = b"".join(b"PRIVMSG #z :" + b"x" * 400 + b"\r\n" for _ in range(8000))
fl.s.settimeout(5)
t0 = time.time()
try:
    fl.s.sendall(payload)
    sent = True
except OSError:
    sent = False
check("cliente congelado: el emisor no se bloquea", sent and time.time() - t0 < 4, "tardó %.1fs" % (time.time() - t0))
t0 = time.time()
ok = alive()
check("cliente congelado: el servidor sigue atendiendo", ok and time.time() - t0 < 2.5, "%.1fs" % (time.time() - t0))
fl.send("PRIVMSG zed :x\r\n")
got = 0
z.s.settimeout(1)
try:
    while got < 200000:
        d_ = z.s.recv(65536)
        if not d_:
            break
        got += len(d_)
except OSError:
    pass
check("al reanudar, el congelado recibe la ráfaga acumulada", got > 100000, str(got))
z.rst()
fl.rst()
time.sleep(0.3)
check("kill -9 de clientes (RST): servidor vivo", alive())
k = C("kil"); k.read(0.5); k.cmd("JOIN #k"); k.send("PRIVMSG #k :mitad de comand")
k.rst()
time.sleep(0.2)
check("kill -9 a mitad de comando: servidor vivo", alive())

# ── 8. Basura ────────────────────────────────────────────────────────────────
g = C(register=False)
g.send(b"\x00\xff\xfe" * 2000 + b"\r\nA" * 3000)
g.read(0.3)
g.close()
check("basura binaria: servidor vivo", alive())

for x in (a, d, e, f):
    x.close()
srv.terminate()
try:
    srv.wait(timeout=5)
except subprocess.TimeoutExpired:
    srv.kill()

ok, total = sum(results), len(results)
print("\nRESULTADO: %d/%d comprobaciones OK" % (ok, total))
sys.exit(0 if ok == total else 1)
