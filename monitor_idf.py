"""Observator local pentru jurnalele ESP-IDF. Nu execută comenzi din jurnale."""
import argparse, os, re, sys, time, tempfile
from pathlib import Path

VERSION = '1.2'

def color_mode():
    if not sys.stdout.isatty() or 'NO_COLOR' in os.environ:
        return False
    if os.name == 'nt':
        import ctypes, msvcrt
        k = ctypes.windll.kernel32
        h = ctypes.c_void_p(msvcrt.get_osfhandle(sys.stdout.fileno()))
        mode = ctypes.c_uint()
        return k.GetConsoleMode(h, ctypes.byref(mode)) and k.SetConsoleMode(h, mode.value | 4)
    return True

colors = color_mode()
def emit(code, msg):
    print(f'\033[{code}m{msg}\033[0m' if colors else msg, flush=True)

APP = re.compile(r'(\S+\.bin) binary size (0x[\da-f]+) bytes\. Smallest app partition is (0x[\da-f]+)', re.I)
BOOT = re.compile(r'Bootloader binary size (0x[\da-f]+) bytes\. (0x[\da-f]+) bytes', re.I)
# Acceptăm calea Windows, dar un diagnostic adăugat după cale trebuie analizat.
NINJA_OBJECT = re.compile(r'\[\d+/\d+\]\s+Building (?:C|CXX|ASM) object (?:[A-Z]:)?[^:]+\.(?:obj|o)', re.I)
# În „error.c:17:2: warning: ...” contează diagnosticul de după numele fișierului.
ERROR = re.compile(r'\berror\b(?!\.\w|[/\\])|failed:|fatal error|traceback|stopped: subcommand failed|'
                   r'^ninja: build stopped|failed to connect|^cmake error')
WARNING = re.compile(r'\bwarning\b(?!\.\w|[/\\])|^warn:')
# esptool afișează versiunea și la generarea locală a imaginilor.
FLASH_ACTIVITY = re.compile(r'^command:.*\s(?:(?:[\w-]+-)?flash|write_flash)(?:\s|$)|'
                            r'writing at 0x|hash of data verified|hard resetting|^wrote \d+ bytes|^connecting\.\.\.')

def size(value):
    return f'{value/1024:.2f}'.rstrip('0').rstrip('.').replace('.', ',') + ' KiB'

class Operation:
    def __init__(self, pid, verbose):
        self.pid, self.verbose = pid, verbose
        self.commands = set()
        self.start = self.last = time.monotonic()
        self.idle = self.flash = self.success = False
        self.errors = self.warnings = 0
        emit(96, f'\n──── {time.strftime("%H:%M:%S")}  •  ESP-IDF  •  PID {pid} ────')

    def line(self, raw):
        line = re.sub(r'\x1b\[[0-?]*[ -/]*[@-~]', '', raw.decode('utf-8','replace'))
        line = re.sub(r'[\x00-\x08\x0b-\x1f\x7f-\x9f]', '', line).strip()
        if not line:
            return
        if self.idle:
            emit(96, f'↳ Jurnal reluat • PID {self.pid}')
            self.idle = False
        self.last = time.monotonic()
        low = line.lower()
        if low.startswith('command:'):
            if line in self.commands and not self.verbose:
                return
            self.commands.add(line)
        if FLASH_ACTIVITY.search(low):
            self.flash = True
        tag, code = ('FLASH',95) if self.flash else ('BUILD',94)
        app, boot = APP.search(line), BOOT.search(line)
        if NINJA_OBJECT.fullmatch(line):
            tag, code = 'BUILD',94
        elif ERROR.search(low):
            self.errors += 1
            tag, code = 'EROARE',91
        elif WARNING.search(low):
            self.warnings += 1
            tag, code = 'AVERTISMENT',93
        elif 'hash of data verified' in low:
            tag, code = 'SEGMENT VERIFICAT',92
        elif re.match(r'^(project build complete\b|successfully built project\b)',low):
            self.success = True
            tag, code = 'COMPILARE CONFIRMATĂ',92
        elif not self.verbose and (app or boot):
            if app:
                name, used, total = app.groups()
                used, total = int(used,16), int(total,16)
            else:
                name = 'Bootloader'
                used, free = [int(x,16) for x in boot.groups()]
                total = used + free
            if total > 0 and used <= total:
                ratio = 100 * used / total
                tag, code = 'MEMORIE',96
                line = (f'{name}  •  {size(used)} / {size(total)}  •  '
                        + f'{ratio:.2f}% ocupat'.replace('.',',')
                        + f'  •  {size(total-used)} liber')
        elif not self.verbose and 'check_sizes.py' in low and 'cmd.exe' in low and re.match(r'^\[\d+/\d+\]', line):
            line = line.split()[0] + ' Verificare dimensiune ' + ('bootloader' if 'bootloader' in low else 'aplicație')
        elif not self.verbose and len(line)>180 and 'cmd.exe /c' in low and re.match(r'^\[\d+/\d+\]', line):
            line = line[:72] + ' … ' + line[-80:]
        emit(code, f'[{tag}] {line}')

    def summary(self):
        self.idle = True
        span = self.last - self.start
        duration = 'sub 0,1 s' if span < .1 else f'{span:.1f} s'.replace('.',',')
        emit(96, f'── PID {self.pid} • Pauză în jurnal • Interval observat {duration}')
        emit(91 if self.errors else 93 if self.warnings else 96,
             f'   Linii cu erori: {self.errors}  |  Cu avertismente: {self.warnings}')
        if self.errors:
            emit(91, '   Verifică diagnosticul și rezultatul final în Codex.')
        elif self.success and not self.flash:
            emit(92, '   Compilare confirmată explicit în jurnal.')
        else:
            emit(93, '   Verifică rezultatul final în Codex. Pauza nu confirmă succesul.')

class Watch:
    def __init__(self, folder, verbose=False):
        self.folder, self.verbose = folder, verbose
        self.logs, self.jobs = {}, {}
        self.poll(initial=True)

    def poll(self, initial=False):
        seen = set()
        for p in self.folder.glob('idf_py_*_output_*'):
            m = re.fullmatch(r'idf_py_std(?:out|err)_output_(\d+)', p.name)
            if not m:
                continue
            pid = m[1]
            seen.add(p)
            try:
                st = p.stat()
                key = (st.st_ino, getattr(st,'st_birthtime',None))
                old = self.logs.get(p)
                if old and (old[0]!=key or st.st_size<old[1] or
                            (st.st_size==old[1] and st.st_mtime_ns!=old[2])):
                    if self.jobs.get(pid) is old[4]:
                        self.jobs.pop(pid,None)
                    old = None
                if old is None:
                    old = [key, st.st_size if initial else 0, st.st_mtime_ns, b'', None]
                    self.logs[p] = old
                if st.st_size != old[1]:
                    with p.open('rb') as f:
                        f.seek(old[1])
                        chunk = f.read(min(524288,st.st_size-old[1]))
                    if not chunk:
                        continue
                    if pid not in self.jobs:
                        self.jobs[pid] = Operation(pid,self.verbose)
                    old[4] = self.jobs[pid]
                    old[1] += len(chunk)
                    old[2] = st.st_mtime_ns
                    parts = re.split(b'[\r\n]',old[3]+chunk)
                    old[3] = parts.pop()
                    old[4].last = time.monotonic()
                    for raw in parts:
                        old[4].line(raw)
                if old[3] and time.monotonic()-old[4].last>1:
                    old[4].line(old[3])
                    old[3] = b''
            except FileNotFoundError:
                continue
            except OSError as exc:
                emit(93, f'Citire amânată pentru {p.name}: {exc}')
        for p in set(self.logs)-seen:
            del self.logs[p]
        for pid,job in list(self.jobs.items()):
            if not job.idle and time.monotonic()-job.last>=3:
                job.summary()
            if time.monotonic()-job.last>600:
                del self.jobs[pid]

def demo(verbose):
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        watch = Watch(folder,verbose)
        emit(96, f'DEMO v{VERSION} • test2 și flash simulat • fără acces la placă')
        for pid,stream,lines in [
            (6484,'err',['Command: ninja all']),
            (6484,'out',['Command: ninja all','[1/5] Building C object mbedtls/error.c.obj',
                         r'[2/5] C:\Windows\system32\cmd.exe /C "python check_sizes.py partition ..."',
                         'test2.bin binary size 0x1d9e0 bytes. Smallest app partition is 0x100000 bytes. 0xe2620 bytes (88%) free.',
                         "[3/5] Performing build step for 'bootloader'",
                         r'[1/1] C:\Windows\system32\cmd.exe /C "python check_sizes.py bootloader ..."',
                         'Bootloader binary size 0x5320 bytes. 0x2ce0 bytes (35%) free.',
                         "[4/5] No install step for 'bootloader'", "[5/5] Completed 'bootloader'"]),
            (9001,'out',['Command: ninja flash','Connecting...','Writing at 0x10000 (50 %)\rWriting at 0x20000 (100 %)','Hash of data verified.','Hard resetting via RTS pin...']),
            (9002,'err',['warning: simulated warning','error: simulated connection failure'])]:
            (folder/f'idf_py_std{stream}_output_{pid}').write_bytes(('\n'.join(lines)+'\n').encode())
            watch.poll()
            if stream=='out' or pid==9002:
                watch.jobs[str(pid)].summary()
        print('Sfârșit demonstrație. Eroarea și avertismentul sunt simulate.')

if __name__ == '__main__':
    args = argparse.ArgumentParser()
    args.add_argument('--demo',action='store_true')
    args.add_argument('--verbose',action='store_true')
    args.add_argument('--build',type=Path,default=Path('build'))
    opts = args.parse_args()
    if hasattr(sys.stdout,'reconfigure'):
        sys.stdout.reconfigure(errors='replace')
    if opts.demo:
        demo(opts.verbose)
    else:
        folder = opts.build.resolve()/'log'
        try:
            watcher = Watch(folder,opts.verbose)
            emit(96, f'ESP-IDF Build & Flash Monitor v{VERSION}  |  Ctrl+C pentru oprire')
            emit(96, str(folder))
            emit(93, 'Aștept mesaje noi. Durata apelului MCP este raportată de Codex.')
            while True:
                watcher.poll()
                time.sleep(.4)
        except KeyboardInterrupt:
            print('Monitor oprit.')
