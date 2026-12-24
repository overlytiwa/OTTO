"""Run the production Linux transport against a private loopback TLS fixture."""
import http.server
import os
from pathlib import Path
import ssl
import subprocess
import sys
import tempfile
import threading
import time


class Handler(http.server.BaseHTTPRequestHandler):
    def do_POST(self):
        assert self.headers["Content-Type"] == "audio/wav"
        body = self.rfile.read(int(self.headers["Content-Length"]))
        if self.path == "/worker":
            assert len(body) == 16044 and body[:4] == b"RIFF" and body[8:12] == b"WAVE"
            assert int.from_bytes(body[24:28], "little") == 16000 and body[36:40] == b"data"
        else:
            assert body == b"RIFF-local-fixture"
        if self.path == "/redirect":
            self.send_response(307)
            self.send_header("Location", "/answer")
            self.end_headers()
            return
        if self.path in ("/delay", "/cancel"):
            time.sleep(3)
        self.send_response(401 if self.path == "/status" else 200)
        self.send_header("Content-Type", "text/plain" if self.path == "/mime" else "application/json")
        payload = b'{"lines":["TRUSTED TLS"]}' if self.path != "/large" else b"x" * 2049
        self.send_header("Content-Length", str(len(payload)))
        self.end_headers()
        try:
            self.wfile.write(payload)
        except (BrokenPipeError, ConnectionResetError, ssl.SSLError):
            pass

    def log_message(self, *args):
        pass


class FixtureServer(http.server.ThreadingHTTPServer):
    def handle_error(self, request, address):
        if not isinstance(sys.exc_info()[1], (BrokenPipeError, ConnectionResetError, ssl.SSLError)):
            super().handle_error(request, address)


def main(executable):
    with tempfile.TemporaryDirectory(prefix="otto-tls-") as temporary:
        root = Path(temporary)
        key, crt = root / "key.pem", root / "localhost.pem"
        subprocess.run(["openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes",
                        "-days", "1", "-subj", "/CN=localhost",
                        "-addext", "subjectAltName=DNS:localhost", "-keyout", str(key),
                        "-out", str(crt)], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        with FixtureServer(("127.0.0.1", 0), Handler) as server:
            context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
            context.load_cert_chain(crt, key)
            server.socket = context.wrap_socket(server.socket, server_side=True)
            thread = threading.Thread(target=server.serve_forever, daemon=True)
            thread.start()
            try:
                port = server.server_address[1]
                env = dict(os.environ, NO_PROXY="localhost,127.0.0.1", no_proxy="localhost,127.0.0.1")
                env.pop("SSL_CERT_FILE", None)
                trusted = dict(env, SSL_CERT_FILE=str(crt))
                url = f"https://localhost:{port}"

                def check(base, route, mode, variables):
                    subprocess.run([executable, base + route, mode], check=True, env=variables, timeout=8)

                check(url, "/answer", "reject", env)
                check(url, "/answer", "accept", trusted)
                check(url, "/worker", "worker", trusted)
                check(f"https://127.0.0.1:{port}", "/answer", "reject", trusted)
                check(url, "/redirect", "reject", trusted)
                check(url, "/large", "reject", trusted)
                check(url, "/mime", "reject", trusted)
                check(url, "/status", "reject", trusted)
                check(url, "/cancel", "cancel", trusted)
                check(url, "/delay", "timeout", trusted)
                print("Trusted HTTPS with async WAV submission, certificate and host rejection, redirect, cap, MIME, status, cancellation and timeout passed.")
            finally:
                server.shutdown()
                thread.join()


if __name__ == "__main__":
    main(sys.argv[1])
