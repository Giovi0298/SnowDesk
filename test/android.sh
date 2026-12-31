#!/bin/bash
# Prova sull'emulatore: installa, apre le impostazioni, imposta lo sfondo, tocca e cattura le schermate.
mkdir -p shots; P=io.github.giovi0298.snowdesk; s() { adb exec-out screencap -p > "shots/$1.png"; }
tapon() { adb shell uiautomator dump /sdcard/u.xml > /dev/null; adb exec-out cat /sdcard/u.xml > shots/u.xml; python3 - "$@" <<'P'
import re,sys,subprocess
x=open('shots/u.xml').read()
for want in sys.argv[1:]:
    for n in re.findall(r'<node [^>]*>',x):
        t=re.search(r' text="([^"]*)"',n).group(1); c=re.search(r'content-desc="([^"]*)"',n).group(1)
        if want.lower() in (t.lower(),c.lower()):
            a=list(map(int,re.search(r'bounds="\[(\d+),(\d+)\]\[(\d+),(\d+)\]"',n).groups())); subprocess.run(['adb','shell','input','tap',str((a[0]+a[2])//2),str((a[1]+a[3])//2)]); print('toccato',want); sys.exit()
print('NON TROVATO',sys.argv[1:],[t for t in re.findall(r' text="([^"]+)"',x)][:40])
P
}
adb install -r SnowDesk.apk; adb logcat -c; adb shell am start -W -n $P/.SettingsActivity; sleep 5; s 1-impostazioni
tapon "Set as wallpaper"; sleep 9; s 2-anteprima
tapon "Set wallpaper" "Set on" "Apply"; sleep 4; s 3-scelta; tapon "Home screen" "Home and lock screens" "Set wallpaper"; sleep 5
adb shell input keyevent HOME; sleep 6; s 4-home; adb shell dumpsys wallpaper | grep -m3 -i snowdesk
adb shell input swipe 200 1500 900 1500 180; sleep 1; s 5-dito
top() { adb shell top -b -n 1 -d 3 | grep -iE "snowdesk|CPU" | head -4; }; sleep 3; top; adb shell dumpsys gfxinfo $P | head -3
# griglia delle icone: accende la voce e segna due righe di caselle
adb shell am start -n $P/.SettingsActivity; sleep 3; adb shell input swipe 500 1900 500 1100 600; sleep 2; tapon "Snow on icons"; sleep 1; s 6-icone
adb shell uiautomator dump /sdcard/u.xml > /dev/null; adb exec-out cat /sdcard/u.xml > shots/u.xml; python3 - <<'P'
import re,subprocess
n=[n for n in re.findall(r'<node [^>]*>',open('shots/u.xml').read()) if 'Icon grid' in n]
if n:
    a=list(map(int,re.search(r'bounds="\[(\d+),(\d+)\]\[(\d+),(\d+)\]"',n[0]).groups())); w,h=a[2]-a[0],a[3]-a[1]; print('griglia',a)
    for c in range(4):
        for y in (.13,.26,.38):
            if (c+int(y*100))%4 and a[1]+h*y<2250: subprocess.run(['adb','shell','input','tap',str(int(a[0]+w*(.16+.227*c))),str(int(a[1]+h*y))])
P
sleep 1; s 7-griglia; adb shell input keyevent HOME; sleep 25; s 8-home-icone; adb shell input swipe 500 1900 500 1500 60
adb shell am start -n $P/.SettingsActivity; sleep 2; for i in 1 2 3; do adb shell input swipe 500 2000 500 300 500; done; sleep 2; s 9-altro
adb logcat -d | grep -E "AndroidRuntime|FATAL|SIGSEGV|libc    :|$P.*(rror|xception)" | head -40; adb shell pidof $P && echo VIVO
pip install -q pillow 2>/dev/null || pip install -q --break-system-packages pillow; python3 - <<'P'
import base64,glob,io
from PIL import Image
for f in sorted(glob.glob('shots/*.png')):
    im=Image.open(f).convert('RGB'); im.thumbnail((540,1200)); b=io.BytesIO(); im.save(b,'JPEG',quality=72); d=base64.b64encode(b.getvalue()).decode()
    for k in range(0,len(d),6000): print('@@IMG',f[6:-4],d[k:k+6000])
P
