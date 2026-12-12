"""A bounded pool of agbcc parser states shared by sequential scope commands.

Only the resident process and its command children inherit the request socket.
The compiler owner hands an idle request/reply pipe pair directly to one client
at a time. Other commands never wait for that compiler or receive its output.
They can always use a private server instead.
"""
import json
import os
import select
import signal
import socket
import tempfile

if __package__:
    from . import fast
else:
    import fast


AVAILABLE = hasattr(os, "fork") and hasattr(socket, "send_fds") and hasattr(socket, "recv_fds")


class _Loan(fast.CompilerPipe):
    def __init__(self, channel, directory, request, response):
        super().__init__(directory, request, response)
        self.channel = channel
        self.good = True

    def active(self):
        return self.good and not select.select([self.channel], [], [], 0)[0]

    def abort(self):
        self.good = False

    def submit(self, suffix, env=None):
        # A lost reply must never be mistaken for the next client's result.
        self.good = False
        super().submit(suffix, env)

    def receive(self):
        result = super().receive()
        self.good = result is not None
        return result

    def close(self):
        super().close()
        with self.channel:
            if self.good:
                try:
                    self.channel.sendall(b"!")
                except OSError:
                    pass


def acquire(pool, workdir, flags, prefix, event):
    """Ask for an exclusive compiler. The source and response socket travel
    together as descriptors, so concurrent clients cannot cross their wires."""
    channel, peer = socket.socketpair()
    received = []
    try:
        with peer, tempfile.TemporaryFile(dir=workdir) as source:
            source.write(json.dumps(flags).encode() + b"\n" + prefix.encode())
            source.seek(0)
            socket.send_fds(pool, [b"?"], [peer.fileno(), source.fileno()])
        channel.settimeout(2)
        message, received, _, _ = socket.recv_fds(channel, 8192, 2)
        if len(received) != 2 or not message:
            return None
        while not message.endswith(b"\0"):
            rest = channel.recv(8192)
            if not rest:
                return None
            message += rest
        event("prefix_hit" if message[0:1] == b"H" else "prefix")
        loan = _Loan(channel, os.fsdecode(message[1:-1]), *received)
        channel, received = None, []
        return loan
    except OSError:
        return None
    finally:
        if channel:
            channel.close()
        for fd in received:
            os.close(fd)


def _reap(servers, active, idle=False):
    for key, server in list(servers.items()):
        channel = active.get(key)
        clean = True
        if channel is not None:
            if not select.select([channel], [], [], 0)[0]:
                continue
            with active.pop(key):
                try:
                    clean = channel.recv(1) == b"!"
                except OSError:
                    clean = False
        if not clean or idle or not server.active():
            if not clean:
                server.abort()
            servers.pop(key).close()


def _serve(listener, compiler, workdir, limit):
    servers, active = {}, {}
    try:
        while True:
            if not select.select([listener], [], [], 120)[0]:
                _reap(servers, active, idle=True)
                continue
            msg, fds, _, _ = socket.recv_fds(listener, 1, 2)
            if not msg:
                break
            if len(fds) != 2:
                for fd in fds:
                    os.close(fd)
                continue
            channel = socket.socket(fileno=fds[0])
            try:
                with os.fdopen(fds[1], "rb") as source:
                    flags = json.loads(source.readline())
                    prefix = source.read().decode()
                key = fast.binary_id(compiler), tuple(flags), prefix
                _reap(servers, active)
                if key in active:
                    continue
                server = servers.get(key)
                hit = server is not None
                if server is None:
                    if len(servers) >= limit:
                        evict = next((k for k in servers if k not in active), None)
                        if evict is None:
                            continue
                        servers.pop(evict).close()
                    server = fast.Server(compiler, flags, prefix, workdir)
                else:
                    # Client stderr is private to its command. The process
                    # opens it with O_APPEND, so truncation leaves no gap.
                    with open(server.stderr_path, "w"):
                        pass
                    del servers[key]  # move the used entry to the back
                servers[key] = server
                msg = (b"H" if hit else b"N") + os.fsencode(server.dir) + b"\0"
                if socket.send_fds(channel, [msg], [server.req_w, server.rep_r]) == len(msg):
                    active[key] = channel
                    channel = None
            except (OSError, ValueError):
                pass
            finally:
                if channel is not None:
                    channel.close()
    finally:
        for channel in active.values():
            channel.close()
        for server in servers.values():
            server.close()


def start(compiler, workdir, limit=4, listener=None):
    """Private child of the resident process. EOF on the inherited endpoint
    ends this owner and all its compiler servers, including after a restart."""
    if not AVAILABLE:
        return None, None
    caller, owner = socket.socketpair()
    pid = os.fork()
    if pid:
        owner.close()
        return caller, pid
    try:
        caller.close()
        if listener:
            listener.close()
        signal.signal(signal.SIGCHLD, signal.SIG_DFL)
        with owner:
            _serve(owner, compiler, workdir, limit)
    finally:
        os._exit(0)
