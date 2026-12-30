"""Compile the real touch and render code into an offline HTML file."""
from pathlib import Path
import base64, subprocess,sys
root=Path(__file__).resolve().parents[1]
(root/"checks").mkdir(exist_ok=True)
flags=["c++","-target","wasm32-wasi","-std=c++17","-O3","-fno-rtti","-fno-exceptions",
       "-fno-stack-protector","-mexec-model=reactor","-Wl,-z,stack-size=262144",
       "-Wl,--initial-memory=9437184","-Imain","-Wl,--strip-all","web/bindings.cpp",
       "main/world.cpp","main/pose.cpp","main/paint.cpp","-o","checks/willow.wasm"]
subprocess.run([sys.executable,"-m","ziglang",*flags],cwd=root,check=True)
html=(root/"web/preview.html").read_text()
for key,file in {"TYPE":"art/bold.woff2","WASM":"checks/willow.wasm","ART":"main/art.bin","WORDS":"main/words.bin","EXAMPLE":"main/interrupt.ima"}.items():
    assert html.count("__"+key+"__")==1
    html=html.replace("__"+key+"__",base64.b64encode((root/file).read_bytes()).decode())
(root/"Preview.html").write_text(html)
print("Offline preview",len(html),"characters")
