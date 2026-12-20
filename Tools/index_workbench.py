"""Index the pinned module registrations; factories remain the runtime source of truth."""
from pathlib import Path
import json, re
root=Path(__file__).resolve().parents[1]
vendor=root/'Vendor/RandomizerX/Source'
modules=[]
for path in [vendor/'Core/Modules.h',*(vendor/'Engines').glob('*.cpp')]:
 text=path.read_text()
 for match in re.finditer(r'(?:v\.push_back|registerModule)\s*\(\s*\{\s*"([^"]+)"\s*,\s*"([^"]+)"',text):
  modules.append({'type':match[1],'category':match[2],'source':str(path.relative_to(root))})
 for ln in text.splitlines():
  if ln.strip().startswith('addVfx<'):
   m=re.search(r'\("([^"]+)"\s*,\s*(E|"Sources")',ln)
   if m:modules.append({'type':m[1],'category':'Effets' if m[2]=='E' else 'Sources','source':str(path.relative_to(root))})
modules.sort(key=lambda m:m['type'])
assert len(modules)==len({m['type'] for m in modules})==84
(root/'Library/workbench-modules.json').write_text(json.dumps({'schema':1,'origin':'RANDOMIZER-X c6799d450abbd2eebb32a3429a93b632db3cc255','modules':modules},ensure_ascii=False,indent=2)+'\n')
print('Indexed 84 unique module factories')
