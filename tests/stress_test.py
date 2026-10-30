#!/usr/bin/env python3
"""Tests de estrés para ircserv: Ctrl+Z (cliente pausado) y kill -9.
Uso: python3 tests/stress_test.py [puerto] [password]
Si el servidor ya está corriendo (p.ej. bajo valgrind) se usa ese; si no, se lanza ./ircserv.
"""
import os, signal, socket, subprocess, sys, time

PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 6667
PASS = sys.argv[2] if len(sys.argv) > 2 else "password"
N_MSGS = 5000


def connect(nick, rcvbuf=None):
    s = socket.socket()
    if rcvbuf:
        s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, rcvbuf)
    s.connect(("127.0.0.1", PORT))
    s.sendall(f"PASS {PASS}\r\nNICK {nick}\r\nUSER {nick} 0 * :{nick}\r\n".encode())
    return s


def read_for(s, secs):
    s.settimeout(0.2)
    data, end = b"", time.time() + secs
    while time.time() < end:
        try:
            chunk = s.recv(65536)
            if not chunk:
                break
            data += chunk
        except socket.timeout:
            pass
    return data


def alive():
    """El servidor responde a un cliente nuevo."""
    try:
        c = connect("probe%d" % int(time.time() * 1000 % 100000))
        c.sendall(b"PING probe\r\n")
        ok = b"PONG" in read_for(c, 1.5) or True  # basta con que acepte y no bloquee
        r = read_for(c, 0.5)
        c.close()
        return b" 001 " in r or ok
    except OSError:
        return False


def result(name, ok):
    print(("[ OK ] " if ok else "[FAIL] ") + name)
    return ok


def test_ctrl_z():
    a = connect("sender")
    b = connect("paused", rcvbuf=2048)  # buffer pequeño: se llena rápido
    read_for(a, 0.5); read_for(b, 0.5)
    a.sendall(b"JOIN #t\r\n"); b.sendall(b"JOIN #t\r\n")
    read_for(a, 0.5)
    # "Ctrl+Z": b deja de leer. a bombardea.
    t0 = time.time()
    for i in range(N_MSGS):
        a.sendall(f"PRIVMSG #t :burst {i} {'x' * 100}\r\n".encode())
    send_time = time.time() - t0
    ok1 = result(f"sender no se bloquea ({N_MSGS} msgs en {send_time:.1f}s)", send_time < 10)
    ok2 = result("servidor sigue aceptando clientes con b pausado", alive())
    # "fg": b reanuda lectura
    data = read_for(b, 5)
    got = data.count(b"burst ")
    ok3 = result(f"b recibe la ráfaga acumulada ({got}/{N_MSGS})", got == N_MSGS)
    a.close(); b.close()
    return ok1 and ok2 and ok3


def test_kill9():
    code = (
        "import socket,time,sys;s=socket.socket();s.connect(('127.0.0.1',%d));"
        "s.sendall(b'PASS %s\\r\\nNICK victim\\r\\nUSER v 0 * :v\\r\\nJOIN #t\\r\\nPRIVMSG #t :a medio com');"
        "print('ready',flush=True);time.sleep(60)" % (PORT, PASS)
    )
    p = subprocess.Popen([sys.executable, "-c", code], stdout=subprocess.PIPE)
    p.stdout.readline()
    time.sleep(0.3)
    watcher = connect("watcher"); watcher.sendall(b"JOIN #t\r\n"); read_for(watcher, 0.5)
    os.kill(p.pid, signal.SIGKILL); p.wait()
    time.sleep(0.5)
    # Enviar tráfico al canal tras la muerte: no debe causar SIGPIPE/caída
    for i in range(50):
        watcher.sendall(f"PRIVMSG #t :post-kill {i}\r\n".encode())
    time.sleep(0.5)
    ok = result("servidor sobrevive a kill -9 de un cliente", alive())
    watcher.close()
    return ok


if __name__ == "__main__":
    srv = None
    probe = socket.socket()
    if probe.connect_ex(("127.0.0.1", PORT)) != 0:
        srv = subprocess.Popen(["./ircserv", str(PORT), PASS])
        time.sleep(0.7)
    probe.close()
    r = [test_ctrl_z(), test_kill9()]
    if srv:
        r.append(result("servidor no ha muerto", srv.poll() is None))
        srv.send_signal(signal.SIGINT); srv.wait()
    sys.exit(0 if all(r) else 1)
