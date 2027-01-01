"""Exercise two CK contexts against an ephemeral loopback server."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def run(server, client, plugins, mode, keys=(), trust=None, host="127.0.0.1"):
    with subprocess.Popen([server, "127.0.0.1", "0", *keys], stdout=subprocess.PIPE, text=True) as process:
        try:
            line = process.stdout.readline().split()
            if len(line) != 2 or line[0] != "Listening":
                raise RuntimeError("Server startup failed")
            env = os.environ.copy()
            if trust:
                env["SSL_CERT_FILE"] = str(trust)
            subprocess.run([client, *plugins, host + ":" + line[1], *mode],
                           check=True, timeout=35, env=env)
        finally:
            process.terminate()
            process.wait(timeout=5)


server, client, *args = sys.argv[1:]
plugins = args[:3]
if len(args) == 3 or args[3] == "predict":
    run(server, client, plugins, args[3:])
else:
    with tempfile.TemporaryDirectory() as work:
        cert, key = Path(work) / "cert.pem", Path(work) / "key.pem"
        config = Path(work) / "openssl.cnf"
        config.write_text("[req]\ndistinguished_name = dn\n[dn]\n", encoding="ascii")
        subprocess.run([args[3], "req", "-config", config, "-x509", "-newkey", "rsa:2048", "-nodes",
                        "-days", "1", "-subj", "/CN=loopback", "-addext", "subjectAltName=IP:127.0.0.1",
                        "-keyout", key, "-out", cert], check=True, stderr=subprocess.PIPE)
        run(server, client, plugins, ["reject"], (cert, key))
        run(server, client, plugins, ["reject"], (cert, key), cert, "localhost")
        run(server, client, plugins, ["reject"])
        run(server, client, plugins, ["wrong-app"], (cert, key), cert)
        run(server, client, plugins, ["tls"], (cert, key), cert)
