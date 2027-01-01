import http.server, threading, subprocess, sys
from collections import defaultdict
requests=defaultdict(list)
data=(bytes(range(251))*38000)[:9*1024*1024+121]
class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        start,end=map(int,self.headers['Range'][6:].split('-'))
        end=min(end,len(data)-1)
        log=requests[self.path]
        log.append(start)
        number=len(log)
        if self.path=='/recover' and number==3:
            self.send_error(503)
            return
        empty=self.path=='/empty' or number==2
        self.send_response(206)
        self.send_header('Content-Range',f'bytes {start}-{end}/{len(data)}')
        self.send_header('Content-Length',str(0 if empty else end-start+1))
        self.end_headers()
        if not empty:
            try: self.wfile.write(data[start:start+77123 if number==1 else end+1])
            except (BrokenPipeError,ConnectionResetError): pass
with http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
    threading.Thread(target=server.serve_forever,daemon=True).start()
    subprocess.run([sys.argv[1],f'http://127.0.0.1:{server.server_port}'],check=True,timeout=22)
    assert requests['/recover'][:4]==[0,77123,77123,77123], requests
    assert not any(len(data)-65536 <= off < len(data) for off in requests['/recover']), requests
    assert len(requests['/empty'])==7,requests
