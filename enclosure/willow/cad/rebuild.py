"""One-command local rebuild of the Willow project. No slicer or device access."""
from pathlib import Path
from argparse import ArgumentParser
import sys,subprocess

HERE=Path(__file__).resolve().parent
ap=ArgumentParser(description=__doc__)
ap.add_argument('--out',type=Path,default=Path('build'))
ap.add_argument('--guide',action='store_true',help='Also render the separate assembly guide')
ap.add_argument('--checks-only',action='store_true',help='Use an existing export, including its 3MF')
a,changes=ap.parse_known_args()
if not __debug__:raise RuntimeError('Use Python with assertions enabled')
root=a.out.resolve()
def call(name,*args):
    print('\nWillow / '+name,flush=True)
    subprocess.run([sys.executable,'-B',str(HERE/(name+'.py')),*map(str,args)],check=True)
where=['--root',root]
scene=root/'scene'
def render(width,spp,*views):
    call('render',*where,'--scene',scene,'--out',root/'preview','--spp',spp,'--width',width,*views)
if not a.checks_only:
    call('build','--out',root,'--scene',scene,*changes)
elif changes:ap.error('Geometry arguments require a full build')
for name in ('board_check','motion','layers','flex'):
    call(name,*where)
if not a.checks_only:
    render(860,128,'plates')
    call('package',*where)
call('verify_project',*where)
if a.guide:
    if not a.checks_only:
        render(1400,256,'Willow','Back')
        render(860,128,'Fit','Gauge','Inside','Board','Slide','Keys','Release')
        render(1480,128,'Cabinet')
    call('guide',*where)
print('\nPassed',root)

