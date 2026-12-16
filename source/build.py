from pathlib import Path
import os,sys,subprocess,zipfile
os.chdir(Path(__file__).resolve().parent)
out=Path('.build/v3/v11').resolve()
out.mkdir(parents=True,exist_ok=True)
os.environ['TMPDIR']=str(out)
os.chdir('v3')
def run(*args):
 subprocess.run([sys.executable,'-B',*args],check=True)
run('core/build_s5u_v11.py')
names=['gyroflow','falseclr','synchro','aria']
for name,flag in zip(names,[2,64,17,256]):
 run('plugins/pack_s5p.py','plugins/'+name+'.c','--name',name,'--flags',str(flag),'--out',out/(name.upper()+'.S5P'))
for mask in [15]:
 files={'S5U.BIN':(out/'S5U.BIN').read_bytes(),'S5PLUG/S5UCORE.BIN':(out/'S5UCORE.BIN').read_bytes()}
 active=[n.upper()+'.S5P' for i,n in enumerate(names) if mask&(1<<i)]
 files['S5PLUG/LIST.TXT']=(''.join(n+'\n' for n in active)).encode()
 for f in active:files['S5PLUG/'+f]=(out/f).read_bytes()
 if mask&2:files['VLOG_FC.VLT']=Path('VLOG_FC.VLT').read_bytes()
 if mask&2:files['ARIA_FC.VLT']=Path('ARIA_FC.VLT').read_bytes()
 files["READ ME.txt"]=b'S5 Plugin Pack 3.0\n\nFree updates\nhttps://rileydeacon.github.io/s5-unlocker/downloads/\n\n1. Back up your card. Use Always On with SD card support on an S5 or S5D running firmware 2.9. Temporary mode cannot load plugins.\n2. Unzip the pack. Copy S5U.BIN, S5PLUG and both .VLT files to the top level of a clean card beside DCIM. Keep older packs separate.\n3. Wait for card activity to stop. Turn off the camera, unplug USB and remove the battery for five seconds. Insert the card, reinstall the battery and turn on the camera. Open Menu \xe2\x86\x92 Video \xe2\x86\x92 Rec Quality once.\n4. Gyroflow saves motion data beside your clips. If a log is missing, check S5PLUG for GYRO_####.gcsv. New logs use Zxy by default. For XYZ, set orient_idx=0 in S5PLUG/GYROFLOW.TXT and repeat step 3. For Synchro Scan set SS/Gain Operation to ANGLE/ISO. Adjust in standby. The frequency locks during recording and for about a second after leaving menus or stopping recording. In V-Log View Assist, load ARIA_FC.VLT into SET4 for ARIA Log or VLOG_FC.VLT for stock V-Log. Then choose Vlog_709 or your own LUT in SET1-3 for monitoring.\n5. ARIA Log replaces V-Log in recorded clips. To keep stock V-Log, change ARIA.S5P to #ARIA.S5P in S5PLUG/LIST.TXT. Do the same for any plugin you want to disable. Save as plain text, keep the list on the card and repeat step 3.\n'
 files["LICENSE.txt"]=Path("../LICENSE").read_bytes()
 with zipfile.ZipFile(Path('../downloads/S5-Plugin-Pack.zip'),'w') as z:
  for name,data in sorted(files.items()):z.writestr(zipfile.ZipInfo(name),data,compress_type=zipfile.ZIP_DEFLATED)
