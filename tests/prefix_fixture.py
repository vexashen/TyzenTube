import http.server, threading, time, subprocess, sys
data=bytes(i%251 for i in range(786432))
requests=[]
class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        time.sleep(.2)
        r=self.headers['Range']
        requests.append(r)
        a,b=map(int,r.split('=')[1].split('-'))
        self.send_response(206)
        self.send_header('Content-Range',f'bytes {a}-{b}/{len(data)}')
        self.send_header('Content-Length',str(b-a+1))
        self.end_headers()
        self.wfile.write(data[a:b+1])
with http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
    threading.Thread(target=server.serve_forever,daemon=True).start()
    subprocess.run([sys.argv[1],f'http://127.0.0.1:{server.server_port}/'],timeout=10,check=True)
    print(requests)
    assert requests==['bytes=0-524287','bytes=524288-786431']
