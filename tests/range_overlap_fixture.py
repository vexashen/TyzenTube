import http.server, threading, time, subprocess, sys
class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        time.sleep(.25)
        self.send_response(206)
        self.send_header('Content-Range','bytes 0-1023/1024')
        self.send_header('Content-Length','1024')
        self.end_headers()
        self.wfile.write(b'a'*1024)
with http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
    threading.Thread(target=server.serve_forever,daemon=True).start()
    subprocess.run([sys.argv[1],f'http://127.0.0.1:{server.server_port}/'],timeout=8,check=True)
