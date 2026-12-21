"""Exercise the actual Qt client using a disposable build and an isolated DB."""
import csv
import os
from pathlib import Path
import shutil
import socket
import sqlite3
import subprocess
import tempfile
import time

root = Path(__file__).resolve().parents[1]
env = os.environ.copy()
env["PATH"] = r"D:\AuroraTools\Qt\5.15.2\mingw81_64\bin;D:\AuroraTools\Qt\Tools\mingw810_64\bin;" + env["PATH"]
env.update(QT_QUICK_BACKEND="software", THERMO_CAPTURE="1", QT_QPA_PLATFORM="offscreen")
with tempfile.TemporaryDirectory(dir=root / "build") as temp, socket.create_server(("127.0.0.1",0)) as server:
    work = Path(temp)
    env["THERMO_DATA"] = temp
    shutil.copytree(root / "app", work / "app")
    header = work / "app/monitor.h"
    header.write_text(header.read_text(encoding="utf-8").replace("host, 18735", f'QStringLiteral("127.0.0.1"), {server.getsockname()[1]}').replace("start(4800)", "start(1500)"),encoding="utf-8")
    for args in [["qmake.exe","app/ru.tpu.Thermo.pro","CONFIG+=release"],["mingw32-make.exe","-j4"]]:
        subprocess.run([shutil.which(args[0],path=env["PATH"]),*args[1:]],cwd=temp,env=env,check=True,stdout=subprocess.DEVNULL)
    server.settimeout(8)
    for count in (1,2):
        with subprocess.Popen([work / "release/ru.tpu.Thermo.exe"],cwd=temp,env=env) as proc:
            with server.accept()[0] as client:
                client.sendall(b"T1,DS18B")
                time.sleep(0.15)
                client.sendall(b"20,-4.25,OK\r\nT1,DS18B20,,NO_SENSOR\r\nT1,DS18B20,200.00,OK\nT1,DS18")
            with server.accept()[0] as client:
                client.sendall(b"B20,45.00,OK\nT1,DS18B20,0.00,OK\n")
                for _ in range(6):
                    if proc.poll() is not None:
                        break
                    time.sleep(0.9)
                    if proc.poll() is None:
                        client.sendall(b"T1,DS18B20,,BAD_DATA\n")
                assert proc.wait(timeout=10)==0
        db=sqlite3.connect(work/"thermo.sqlite")
        rows=db.execute("select temperature_c,status from measurements order by id").fetchall()
        db.close()
        assert any(s=="BAD_DATA" and t is None for t,s in rows)
        assert [r for r in rows if r[1]!="BAD_DATA"]==[(-4.25,"OK"),(None,"NO_SENSOR"),(0.0,"OK")]*count,rows
        with (work/"measurements.csv").open() as stream:
            assert [(float(r["temperature_c"]) if r["temperature_c"] else None,r["status"]) for r in csv.DictReader(stream)]==rows
        print("PASS",count,rows)

