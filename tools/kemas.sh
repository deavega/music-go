# kemas.sh: bangun bersih lalu buat MusicGO-PSP.zip di folder tujuan ($1)
set -e; cd "$(dirname "$0")/.."; T=$(mktemp -d); cp -r . $T/b; cd $T/b; find . -name "*.o" -delete; make -j8 >/dev/null; mkdir $T/MusicGO; cp EBOOT.PBP $T/MusicGO/
python3 -c "
import re;t=open('README.md').read();t=t.split('## Building')[0];t=re.sub(r'<img[^>]*>\n+','',t);t=re.sub(r'!\[.*?\]\(.*?\)\n+','',t);t=re.sub(r'\[([^\]]+)\]\(([^)]+)\)',r'\1 (\2)',t).replace('**','').replace('\`','');t=re.sub(r'^#+ ','',t,flags=re.M);t=re.sub(r'^\|---.*\n','',t,flags=re.M);t=re.sub(r'^\| (.*?) \| (.*?) \|$',r'\1: \2',t,flags=re.M).replace('Screen: Buttons\n','');open('$T/MusicGO/README.txt','w',newline='\r\n').write(t)"
cd $T; rm -f "$1/MusicGO-PSP.zip"; zip -qr "$1/MusicGO-PSP.zip" MusicGO; ls -l "$1/MusicGO-PSP.zip" MusicGO
