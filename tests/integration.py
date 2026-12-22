"""Standard-library acceptance run against the actual command-line executable."""
from pathlib import Path
import csv
import itertools
import json
import subprocess
import tempfile
import statistics

EXE = Path("build/fern").resolve()
REPORT = Path("build/reports")
REPORT.mkdir(exist_ok=True)

def run(folder, *args, mesh=False, fail=False):
    cmd = [str(EXE), "--out", str(folder), *map(str, args)]
    if not mesh:
        cmd.append("--no-mesh")
    r = subprocess.run(cmd, capture_output=True, text=True)
    if fail:
        assert r.returncode != 0, cmd
        return
    assert r.returncode == 0, r.stderr
    with (folder/"sample.json").open() as f:
        return json.load(f)

def table(path):
    with path.open() as f:
        return [{k:float(v) for k,v in row.items()} for row in csv.DictReader(f)]

def write(label, records):
    with (REPORT/(label+".csv")).open("w", newline="") as f:
        out = csv.DictWriter(f, fieldnames=records[0], lineterminator="\n")
        out.writeheader()
        out.writerows(records)

def experiment(root):
    records, pairs, lookup = [], [], {}
    for light, dry, n in itertools.product([75,300], [0,14,21], [0,120]):
        folder = root/"matrix"
        r = run(folder, "--days",28,"--ppfd",light,"--dry",dry,"--feed",n)
        assert r["genome"] == ["11101110","10110111"] and r["seed"] == 42
        d = table(folder/"growth.csv")
        for day in (1,7,14,28):
            rec = dict(ppfd=light, dry_days=dry, feed=n, day=day)
            for col in ("shield_cm2","antler_cm2","moss_ml","tissue_ml","mobile_mgN","carbon_mgC"):
                rec[col] = round(d[day][col],5)
            rec["gross_mgC_sum"] = round(sum(x["gross_mgC"] for x in d[:day+1]),4)
            rec["loss_peak"] = round(max(x["loss_peak"] for x in d[:day+1]),5)
            records.append(rec)
        lookup[light,dry,n] = rec
    for a,b in itertools.combinations(lookup,2):
        changed = [i for i in range(3) if a[i]!=b[i]]
        if len(changed)!=1:
            continue
        pairs.append(dict(factor=("light","withhold","feed")[changed[0]],
                          a=str(a), b=str(b), **{k:round(lookup[b][k]-lookup[a][k],5)
                          for k in ("shield_cm2","antler_cm2","gross_mgC_sum","loss_peak","mobile_mgN")}))
    assert len(pairs)==24
    assert lookup[300,0,120]["shield_cm2"] > lookup[75,0,120]["shield_cm2"]
    assert lookup[300,0,120]["shield_cm2"] > lookup[300,14,120]["shield_cm2"]
    assert lookup[300,0,120]["shield_cm2"] > lookup[300,0,0]["shield_cm2"]
    assert lookup[300,14,120]["loss_peak"] > lookup[300,0,120]["loss_peak"]
    # Reduced transpiring area buffers the 14 d treatment. Keep it, and
    # exercise the same severe-stress threshold with a separate longer dry run.
    assert lookup[300,21,120]["loss_peak"] > .15
    assert lookup[300,21,120]["shield_cm2"] < lookup[300,14,120]["shield_cm2"]
    write("factorial", records)
    write("pairs", pairs)
    print("12 environments, 48 samples, 24 matched contrasts OK")

def replay(root):
    opts = ["--plant",2,"--dry",14,"--seed",61,"--weather",.085]
    ref = run(root/"full",*opts,"--days",365,mesh=True)
    run(root/"head",*opts,"--days",14)
    run(root/"restart",*opts,"--days",15,"--resume",root/"head/state.frn1")
    result = run(root/"tail",*opts,"--days",365,"--resume",root/"restart/state.frn1",mesh=True)
    assert ref == result
    for filename in ("state.frn1", "shield_new.frn", "antler_0.frn", "antler_1.frn"):
        assert (root/"full"/filename).read_bytes()==(root/"tail"/filename).read_bytes()
    for filename in ["hourly.csv","growth.csv"]:
        lines = []
        for i,directory in enumerate(["head","restart","tail"]):
            part = (root/directory/filename).read_text().splitlines()
            lines.extend(part[1+(i>0 and filename=="growth.csv"):])
        assert lines==(root/"full"/filename).read_text().splitlines()[1:]
    run(root/"invalid","--days",365,"--resume",root/"head/state.frn1",fail=True)
    (root/"truncated").write_bytes((root/"head/state.frn1").read_bytes()[:100])
    run(root/"invalid",*opts,"--resume",root/"truncated",fail=True)
    for flag,value in (("--ppfd","nan"),("--interval",0),("--days",-1),("--feed",1e20)):
        run(root/"bad",flag,value,fail=True)
    print("365 days, two restarts around rewetting, hourly CSV + meshes byte-identical")

def meshes(root):
    rows = []
    for i in (0,1,2,3,10,12):
        r = run(root/str(i),"--plant",i,"--detail",1,mesh=True)
        rows.append(dict(plant=i,genome="/".join(r["genome"]),silver=r["silver"],
                    shield_cm2=round(1e4*r["meshes"][0]["area"],3),
                    antler_cm2=round(1e4*r["meshes"][2]["area"],3)))
    assert rows[2]["genome"]!=rows[3]["genome"] and rows[2]["antler_cm2"]!=rows[3]["antler_cm2"]
    assert rows[2]["genome"]==rows[4]["genome"] and rows[2]["genome"]!=rows[5]["genome"]
    for k in ("antler_0","shield_new"):
        assert (root/"2"/(k+".frn")).read_bytes()!=(root/"3"/(k+".frn")).read_bytes()
    for case,args in {"normal":[],"dim":["--ppfd",75],"dry":["--dry",28],
                      "poor":["--feed",0],"detail":["--detail",3]}.items():
        run(root/case,"--days",28,*args,mesh=True)
    for case in ("dim","dry","poor"):
        for k in ("shield_old","antler_1","antler_2"):
            assert (root/"normal"/(k+".frn")).read_bytes()==(root/case/(k+".frn")).read_bytes()
        for k in ("shield_new","antler_0"):
            assert (root/"normal"/(k+".frn")).read_bytes()!=(root/case/(k+".frn")).read_bytes()
    assert (root/"normal/growth.csv").read_bytes()==(root/"detail/growth.csv").read_bytes()
    write("family",rows)
    print("Two founder lines and siblings expressed; old geometry fixed; display LOD independent")

def variability(root):
    summary = []
    for light in (75,300):
        for seed in range(1,33):
            r = run(root/"vary","--days",28,"--ppfd",light,"--weather",.08,"--seed",seed)
            last = table(root/"vary/growth.csv")[-1]
            summary.append(dict(seed=seed,ppfd=light,shield_cm2=round(last["shield_cm2"],4),
                                antler_cm2=round(last["antler_cm2"],4),genome="/".join(r["genome"])))
    effects = [b["shield_cm2"]-a["shield_cm2"] for a,b in zip(summary[:32],summary[32:])]
    assert min(effects)>0 and statistics.stdev(effects)>0
    quant = statistics.quantiles(effects,n=20,method="inclusive")
    write("variation",summary)
    print("32 paired seeds, D28 shield cm2 difference p05 / p50 / p95",
          *[round(x,2) for x in (quant[0],quant[9],quant[-1])])

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as temp:
        root=Path(temp)
        replay(root)
        experiment(root)
        meshes(root)
        variability(root)
