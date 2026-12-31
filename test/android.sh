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
adb shell am start -n $P/.SettingsActivity; sleep 3; adb shell input swipe 500 1900 500 700 500; sleep 2; s 6-icone; adb shell input swipe 500 1900 500 300 400; adb shell input swipe 500 1900 500 300 400; sleep 2; s 7-altro
adb logcat -d | grep -E "AndroidRuntime|FATAL|SIGSEGV|libc    :|$P.*(rror|xception)" | head -40; adb shell pidof $P && echo VIVO
