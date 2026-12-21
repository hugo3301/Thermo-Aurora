"""Check a consistent prefix of the two logs while the app is running."""
from pathlib import Path
import csv
import sqlite3
import os
from datetime import datetime

root = Path(os.getenv("THERMO_DATA") or Path(os.environ["APPDATA"]) / "ru.tpu.Thermo")
with (root / "measurements.csv").open(encoding="utf-8", newline="") as stream:
    rows = list(csv.DictReader(stream))
with sqlite3.connect((root / "thermo.sqlite").as_uri()+"?mode=ro", uri=True) as db:
    stored = db.execute("SELECT received_at_utc,sensor,temperature_c,status FROM measurements ORDER BY id LIMIT ?",(len(rows),)).fetchall()
assert rows and len(rows) == len(stored)
for row, values in zip(rows, stored):
    val = float(row["temperature_c"]) if row["temperature_c"] else None
    assert (row["received_at_utc"],row["sensor"],val,row["status"]) == values, row
    assert (val is not None) == (row["status"]=="OK")
    datetime.fromisoformat(row["received_at_utc"].replace("Z","+00:00"))
print(len(rows),"matched",stored[0],stored[-1])

