#!/bin/sh
# render the two matched views and put them beside the photographs
powershell.exe -NoProfile -ExecutionPolicy Bypass -File build.ps1 2>&1 | grep -E "error|warning|fail" | head; ./bin/TurbofanRT.exe shot --name=ramp,face --w=${1:-1500} --spp=${2:-320} | tail -2 && python tools/compare.py ramp,face mix && python -c "
from PIL import Image
a=[Image.open(f'shots/t/cmp_{n}.jpg') for n in ('ramp','face')]; w=2000
a=[i.resize((w,int(i.height*w/i.width)),3) for i in a]; s=Image.new('RGB',(w,a[0].height+a[1].height+8)); s.paste(a[0],(0,0)); s.paste(a[1],(0,a[0].height+8)); s.save('shots/t/cmp.jpg',quality=91)"
