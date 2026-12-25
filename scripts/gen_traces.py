"""Create row-wise and column-wise traces for a 256x256 int matrix."""
from pathlib import Path

N, INT = 256, 4
out = Path(__file__).resolve().parent.parent / "traces"
for name in ("row", "column"):
    with open(out / f"{name}.trace", "w") as f:
        for i in range(N):
            for j in range(N):
                r, c = (i, j) if name == "row" else (j, i)
                f.write(f"R {(r * N + c) * INT:x}\n")
print("Wrote traces/row.trace and traces/column.trace")
