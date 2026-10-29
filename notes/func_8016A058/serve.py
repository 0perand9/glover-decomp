"""Tiny live-reload server for the ROM-vs-built diff.

    python3 serve.py [port]      (run from the glover repo root)

Watches the C sources, rebuilds the page when any of them changes, and pushes a
reload to every open tab over Server-Sent Events -- no polling, no F5.
"""
import os, sys, time, threading, subprocess, http.server, socketserver

HERE = os.path.dirname(os.path.abspath(__file__))
PAGE = os.path.join(HERE, 'asmdiff.html')
SRC  = [os.path.join(HERE, f) for f in
        ('sections.c', 'types.h', 'head_wip.c', 'tail.c', 'wire.py', 'viewer.py')]
PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8765

version = 0
status  = 'starting'
lock    = threading.Condition()

LIVE = """<script>
(function(){
 const es=new EventSource('/events');
 es.onmessage=e=>{
   if(e.data==='reload'){sessionStorage.setItem('y',scrollY);location.reload();}
   else{const s=document.getElementById('build');if(s)s.textContent=e.data;}
 };
 const y=sessionStorage.getItem('y');
 if(y){addEventListener('load',()=>scrollTo(0,+y));sessionStorage.removeItem('y');}
})();
</script>"""

def stamps():
    return tuple(os.stat(p).st_mtime for p in SRC if os.path.exists(p))

def build():
    global status
    t0 = time.time()
    r = subprocess.run(['sh', os.path.join(HERE, 'view.sh')],
                       capture_output=True, text=True, cwd=os.getcwd())
    out = (r.stdout + r.stderr).strip().splitlines()
    tail = out[-1] if out else ''
    if 'wrote' in tail:
        status = f"{tail.split('(')[-1].rstrip(')')} · {time.time()-t0:.1f}s"
    else:
        status = 'BUILD FAILED — ' + (tail[:120] or 'see terminal')
        print('\n'.join(out[-12:]))
    return status

def watcher():
    global version
    last = None
    while True:
        try: cur = stamps()
        except OSError: cur = last
        if cur != last:
            last = cur
            print(f"[{time.strftime('%H:%M:%S')}] rebuilding…", flush=True)
            s = build()
            print(f"[{time.strftime('%H:%M:%S')}] {s}", flush=True)
            with lock:
                version += 1
                lock.notify_all()
        time.sleep(1)

class H(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def do_GET(self):
        if self.path.startswith('/events'):
            self.send_response(200)
            self.send_header('Content-Type', 'text/event-stream')
            self.send_header('Cache-Control', 'no-cache')
            self.end_headers()
            seen = version
            try:
                self.wfile.write(f"data: {status}\n\n".encode()); self.wfile.flush()
                while True:
                    with lock:
                        lock.wait(timeout=15)
                        v, s = version, status
                    if v != seen:
                        seen = v
                        self.wfile.write(f"data: {s}\n\n".encode())
                        self.wfile.write(b"data: reload\n\n")
                    else:
                        self.wfile.write(b": ping\n\n")
                    self.wfile.flush()
            except Exception:
                return
        else:
            try: body = open(PAGE, 'rb').read()
            except OSError:
                self.send_error(503, 'building, refresh in a moment'); return
            body = body.replace(b'</header>',
                     b'<span class="pill" id=build>live</span></header>' + LIVE.encode(), 1)
            self.send_response(200)
            self.send_header('Content-Type', 'text/html; charset=utf-8')
            self.send_header('Cache-Control', 'no-store')
            self.send_header('Content-Length', str(len(body)))
            self.end_headers()
            self.wfile.write(body)

class S(socketserver.ThreadingTCPServer):
    daemon_threads = True; allow_reuse_address = True

if __name__ == '__main__':
    threading.Thread(target=watcher, daemon=True).start()
    print(f"\n  http://localhost:{PORT}\n  watching {len(SRC)} files — edit and save, the page reloads itself\n", flush=True)
    S(('127.0.0.1', PORT), H).serve_forever()
