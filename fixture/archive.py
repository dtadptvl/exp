import hashlib,shutil,sys,zipfile
from pathlib import Path

root=Path(sys.argv[1]).resolve()
dest=root/"archive";dest.mkdir(exist_ok=True)
for src,name in [(root/"REPORT.md","README.md"),(root/"REPRODUCE.md","REPRODUCE.md"),(root/"TRIALS.csv","TRIALS.csv")]:
    shutil.copyfile(src,dest/name)
shutil.copytree(root/"fixture",dest/"fixture",dirs_exist_ok=True)
out=root/"MapDrawer-nonblocking-evidence.zip"
logs={"meta.csv","frames.csv","messages.csv","plan.csv","engine.tsv","handoff.csv","exit.txt","mode.txt","actor-qpc.txt","stdout.txt","stderr.txt","world.csv","world-size.txt"}
with zipfile.ZipFile(out,"w",zipfile.ZIP_DEFLATED,compresslevel=6) as z:
    for n in ("REPORT.md","REPRODUCE.md","TRIALS.csv"):z.write(root/n,n)
    for p in sorted((root/"fixture").iterdir()):
        if p.suffix in {".py",".txt",".cpp"}:z.write(p,p.relative_to(root))
    for p in sorted((root/"images").iterdir()):
        if p.suffix in {".png",".gif"}:z.write(p,p.relative_to(root))
    for run in sorted((root/"runs").iterdir()):
        for p in sorted(run.iterdir()):
            if p.is_file() and p.name in logs:z.write(p,p.relative_to(root))
    z.write(root/"baseline/UNCHANGED.txt","baseline/UNCHANGED.txt")
with zipfile.ZipFile(out) as z:
    print(len(z.namelist()),"verified evidence archive entries")
    assert z.testzip() is None
    assert not any(p.endswith((".bgra",".exe",".ini")) for p in z.namelist())
shutil.copyfile(out,dest/out.name)
with out.open("rb") as f:sha=hashlib.file_digest(f,"sha256").hexdigest()
(dest/"SHA256SUMS").write_text(f"{sha}  {out.name}\n",encoding="ascii")
print(sha,out,out.stat().st_size)
