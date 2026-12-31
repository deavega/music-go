"""YouTube Music tiruan untuk pengujian. Jawaban halaman memakai contoh rekaman dari ytmusicapi dan NewPipeExtractor (tidak disertakan di sini):
CONTOH = folder tests/data milik ytmusicapi, /tmp/srm_<jenis><n>.gz = jawaban pencarian."""
import http.server,ssl,threading,os,json,time,subprocess,random,gzip,hashlib,re
from urllib.parse import urlparse,parse_qs,unquote
D='/tmp/srm';C=os.environ.get('CONTOH','/tmp/yma/tests/data');MODE=os.environ.get('MODE','');L=int(os.environ.get('LAJU','250'));os.makedirs(D,exist_ok=True)
def sh(*a):subprocess.run(a,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
def siap():
    if os.path.exists(D+'/ok'):return
    sh('openssl','req','-x509','-newkey','rsa:2048','-nodes','-keyout',D+'/ca.key','-out',D+'/ca.pem','-days','900','-subj','/CN=CA Uji','-addext','basicConstraints=critical,CA:TRUE');sh('openssl','x509','-in',D+'/ca.pem','-outform','DER','-out',D+'/uji-ca.der')
    open(D+'/x','w').write('subjectAltName='+','.join('DNS:'+h for h in('*.youtube.com','*.googleapis.com','*.googlevideo.com','*.googleusercontent.com','*.ytimg.com','*.ggpht.com','lrclib.net')))
    sh('openssl','ecparam','-name','prime256v1','-genkey','-noout','-out',D+'/s.key');sh('openssl','req','-new','-key',D+'/s.key','-out',D+'/s.csr','-subj','/CN=uji');sh('openssl','x509','-req','-in',D+'/s.csr','-CA',D+'/ca.pem','-CAkey',D+'/ca.key','-CAcreateserial','-out',D+'/s.pem','-days','800','-extfile',D+'/x')
    n="0.22*sin(2*PI*t*220*pow(2\\,floor(mod(t*2\\,8))/12))+0.18*sin(2*PI*t*110)*(0.5+0.5*cos(2*PI*2*t))";lagu=f"aevalsrc='{n}|{n}':d=184:s=44100"
    sh('ffmpeg','-y','-f','lavfi','-i',lagu,'-c:a','aac','-b:a','128k',D+'/lc.m4a')
    sh('ffmpeg','-y','-i',D+'/lc.m4a','-c','copy','-movflags','+dash+frag_keyframe+empty_moov+default_base_moof','-frag_duration','10000000',D+'/140.mp4')
    sh('ffmpeg','-y','-i',D+'/lc.m4a','-c','copy','-f','hls','-hls_time','5','-hls_playlist_type','vod','-hls_segment_type','mpegts','-hls_segment_filename',D+'/s%03d.ts',D+'/x.m3u8')
    d=open(D+'/x.m3u8').read();open(D+'/dur','w').write(json.dumps(re.findall(r'EXTINF:([\d.]+)',d)))
    for i in range(len(re.findall('EXTINF',d))):sh('ffmpeg','-y','-i',D+'/s%03d.ts'%i,'-c','copy','-f','adts',D+'/s%03d.aac'%i)
    for it,g in((160,'256x144'),(133,'426x240')):sh('ffmpeg','-y','-f','lavfi','-i',f"testsrc2=s={g}:r=30:d=184,drawtext=text='%{{pts}}':fontsize=h/4:x=(w-tw)/2:y=h/3:fontcolor=white:box=1:boxcolor=black",'-c:v','libx264','-profile:v','main','-pix_fmt','yuv420p','-b:v','110k' if it==160 else '260k','-g','150','-bf','2','-refs','3','-movflags','+dash+default_base_moof+global_sidx+frag_keyframe',D+f'/{it}.mp4')
    open(D+'/ok','w').close()
J=lambda f:json.load(open(C+'/'+f))
def songs():
    o=[]
    def w(x):
        if isinstance(x,dict):
            for k,v in x.items():
                if k=='musicResponsiveListItemRenderer':
                    c=v['flexColumns'];r=lambda i:c[i]['musicResponsiveListItemFlexColumnRenderer']['text'].get('runs',[{}])
                    o.append((v.get('playlistItemData',{}).get('videoId'),r(0)[0].get('text'),r(1),v['thumbnail']['musicThumbnailRenderer']['thumbnail']))
                else:w(v)
        elif isinstance(x,list):[w(y) for y in x]
    w(J('2024_03_get_playlist_public.json'));return [x for x in o if x[0]]
SONG=None
def nyala(id,kl):
    base=dict(playabilityStatus=dict(status='OK'),videoDetails=dict(videoId=id,lengthSeconds='184',isLive=False,shortDescription='x "{[ y'*50))
    cap=MODE=='CAP' and random.random()<.5 or MODE=='CAPTERUS';u=lambda it:f'https://rr1.googlevideo.com/videoplayback?expire=1&id={id}&itag={it}&fexp=1,{"52227522" if cap and MODE!="CAPTERUS" else 7}&cap={int(cap)}&sig='+'A'*900
    f=[dict(itag=251,url=u(251),mimeType='audio/webm'),dict(itag=140,url=u(140)+'&dub=1',contentLength='5',audioTrack=dict(audioIsDefault=False)),dict(itag=140,url=u(140),mimeType='audio/mp4; codecs="mp4a.40.2"',contentLength=str(os.path.getsize(D+'/140.mp4')),approxDurationMs='184000',loudnessDb=4.2,audioTrack=dict(audioIsDefault=True))]
    if MODE!='TANPAVIDEO':
        for it in(133,160):
            b=open(D+f'/{it}.mp4','rb').read(4<<16);i=b.index(b'sidx')-4;f.append(dict(itag=it,url=u(it),mimeType='video/mp4; codecs="avc1.4d400c"',contentLength=str(os.path.getsize(D+f'/{it}.mp4')),approxDurationMs='184000',initRange=dict(start='0',end=str(i-1)),indexRange=dict(start=str(i),end=str(i+int.from_bytes(b[i:i+4],'big')-1))))
    if MODE=='TOLAK' and kl=='VISIONOS':return dict(playabilityStatus=dict(status='LOGIN_REQUIRED',reason="Sign in to confirm you're not a bot"))
    if MODE=='HABIS':return dict(playabilityStatus=dict(status='UNPLAYABLE',reason='Video unavailable'))
    base['streamingData']=dict(adaptiveFormats=f,hlsManifestUrl='https://manifest.googlevideo.com/api/manifest/hls_variant/'+'x/'*400+'file/index.m3u8')
    if MODE=='HLS':base['streamingData']['adaptiveFormats']=f[:1]
    return base
class S(http.server.BaseHTTPRequestHandler):
    protocol_version='HTTP/1.1'
    def log_message(s,*a):open('/tmp/srm.log','a').write(s.headers.get('Host','')+' '+s.requestline[:150]+'\n')
    def k(s,st,b=b'',t='application/json'):
        z='gzip' in (s.headers.get('Accept-Encoding') or '') and len(b)>200
        if z:b=gzip.compress(b)
        s.send_response(st);s.send_header('Content-Type',t)
        if z:s.send_header('Content-Encoding','gzip');s.send_header('Transfer-Encoding','chunked')
        else:s.send_header('Content-Length',str(len(b)))
        s.end_headers()
        if z:
            for i in range(0,len(b),3001):c=b[i:i+3001];s.wfile.write(b'%x\r\n'%len(c)+c+b'\r\n');time.sleep(3/L)
            s.wfile.write(b'0\r\n\r\n')
        else:
            for i in range(0,len(b),16384):s.wfile.write(b[i:i+16384]);time.sleep(len(b[i:i+16384])/1024/L)
    def do_GET(s):s.j(None)
    def do_POST(s):s.j(json.loads(s.rfile.read(int(s.headers['Content-Length']))))
    def j(s,b):
        try:s.g(b)
        except(BrokenPipeError,ConnectionResetError,ssl.SSLError):pass
    def g(s,b):
        global SONG
        h=s.headers['Host'];u=urlparse(s.path);q=parse_qs(u.query);p=u.path.replace('/youtubei/v1/','');js=lambda o:s.k(200,json.dumps(o,separators=(',',':')).encode())
        if SONG is None:SONG=songs()
        if p=='visitor_id':return js(dict(responseContext=dict(visitorData='Cgt'+'v'*300)))
        if p=='player':return js(nyala(b['videoId'],b['context']['client']['clientName']))
        if p=='search':
            pr=(b.get('params')or'');k='musicsongs' if 'IARAA' in pr else 'musicvideos' if 'IABAB' in pr else 'musicalbums' if 'AGAEg' in pr else 'musicplaylists' if 'AgACgB' in pr else 'musicartists'
            return s.k(200,gzip.open(f'/tmp/srm_{k}{1 if "ctoken" in q or "continuation" in b else 0}.gz').read())
        if p=='next':
            r=random.Random(b.get('videoId') or b.get('playlistId'));L_=r.sample(SONG,25);v=[x for x in SONG if x[0]==b.get('videoId')];L_=v+[x for x in L_ if x not in v] or L_
            it=[dict(playlistPanelVideoRenderer=dict(title=dict(runs=[dict(text=x[1])]),longBylineText=dict(runs=x[2]+[dict(text=' • '),dict(text='1.2B views')]),thumbnail=x[3],lengthText=dict(runs=[dict(text='3:04')]),videoId=x[0])) for x in L_]
            it[2]=dict(playlistPanelVideoWrapperRenderer=dict(primaryRenderer=it[2],counterpart=[dict(counterpartRenderer=it[3])]))
            return js(dict(contents=dict(singleColumnMusicWatchNextResultsRenderer=dict(tabbedRenderer=dict(watchNextTabbedResultsRenderer=dict(tabs=[dict(tabRenderer=dict(title='Up next',content=dict(musicQueueRenderer=dict(content=dict(playlistPanelRenderer=dict(contents=it)))))),dict(tabRenderer=dict(title='Lyrics',endpoint=dict(browseEndpoint=dict(browseId='MPLYt_abc-17'))))]))))))
        if p=='browse':
            i=b.get('browseId','')
            if i.startswith('MPLY'):
                if b['context']['client']['clientName']=='ANDROID_MUSIC':return js(dict(contents=dict(elementRenderer=dict(newElement=dict(type=dict(componentType=dict(model=dict(timedLyricsModel=dict(lyricsData=dict(timedLyricsData=[dict(lyricLine=f'Baris uji nomor {n}',cueRange=dict(startTimeMilliseconds=str(n*4000))) for n in range(40)]))))))))))
                return js({})
            if i=='FEmusic_charts':return js(J('2026_07_get_charts_us_albums_no_genres.json'))
            if i.startswith('MPRE'):return js(J('2026_05_get_album.json'))
            if i.startswith('UC'):return js(J('2026_05_get_artist1.json'))
            if i.startswith('VL'):return js(J('2024_03_get_playlist_public.json' if ord(i[-1])%2 else '2025_12_get_playlist_audio.json'))
            if 'ctoken' in q or 'continuation' in b:return js(J('2025_12_get_playlist_audio.json'))
            return js(J('2025_11_get_explore.json')) if i else s.k(400)
        if h=='lrclib.net':
            if 'track_name' in q and MODE!='TANPALIRIK' and len(q['track_name'][0])%4:
                t='\n'.join(f'[{n//60:02d}:{n%60:02d}.50] '+x for n,x in zip(range(2,180,4),['Pagi datang pelan di ujung jalan','Lampu kota padam satu per satu','','Aku menunggu di bangku taman yang panjang sekali sampai baris ini harus dibungkus dua','Angin membawa kabar darimu']*9))
                return js(dict(id=1,trackName='x',duration=184.0,instrumental=False,plainLyrics='a\nb\nc',syncedLyrics=t))
            return s.k(404,b'{"code":404}')
        if 'googleusercontent' in h or 'ytimg' in h or 'ggpht' in h:
            from PIL import Image,ImageDraw
            import io,colorsys
            r=random.Random(u.path.split('=')[0]);c=[tuple(int(v*255) for v in colorsys.hsv_to_rgb(r.random(),r.uniform(.35,.8),r.uniform(.45,.95))) for _ in range(4)];W,H=(320,180) if 'ytimg' in h else (226,226);im=Image.new('RGB',(W,H),c[0]);d=ImageDraw.Draw(im)
            for z in c[1:]:x,y,a=r.randint(0,W),r.randint(0,H),r.randint(30,110);d.ellipse((x-a,y-a,x+a,y+a),fill=z)
            o=io.BytesIO();im.save(o,'JPEG',quality=85);return s.k(200,o.getvalue(),'image/jpeg')
        if h=='manifest.googlevideo.com':
            if 'hls_variant' in u.path:return s.k(200,('#EXTM3U\n#EXT-X-INDEPENDENT-SEGMENTS\n#EXT-X-MEDIA:URI="https://manifest.googlevideo.com/api/a/233/index.m3u8",TYPE=AUDIO,GROUP-ID="233",NAME="Default"\n#EXT-X-MEDIA:URI="https://manifest.googlevideo.com/api/a/234/'+'y/'*300+'index.m3u8",TYPE=AUDIO,GROUP-ID="234",NAME="Default",DEFAULT=YES\n#EXT-X-STREAM-INF:BANDWIDTH=1\nhttps://x\n').encode(),'x')
            ds=json.load(open(D+'/dur'));return s.k(200,('#EXTM3U\n'+''.join(f'#EXTINF:{x},\nhttps://rr1.googlevideo.com/seg/{n}/'+'z'*1200+'\n' for n,x in enumerate(ds))+'#EXT-X-ENDLIST\n').encode(),'x')
        if h=='rr1.googlevideo.com':
            if u.path.startswith('/seg/'):b=b'ID3\x04\0\0\0\0\0\x3f'+b'\0'*63+open(D+'/s%03d.aac'%int(u.path.split('/')[2]),'rb').read();return s.k(200,b,'audio/aac')
            a,e=map(int,q['range'][0].split('-'))
            if q.get('itag',[''])[0] in('160','133'):
                S.vn=getattr(S,'vn',0)+1
                if MODE=='VTOLAK' and S.vn%3==0:return s.k(403)
                if MODE=='VPUTUS' and random.random()<.3:s.connection.shutdown(2);return
                return s.k(200,open(D+'/'+q['itag'][0]+'.mp4','rb').read()[a:e+1],'video/mp4')
            if (MODE=='POTONG' or q.get('cap')==['1']) and e>=1<<20:return s.k(403)
            if MODE=='TETES' and 'e' not in S.__dict__.get('x',''):
                S.tn=getattr(S,'tn',0)+1
                if S.tn<3:
                    s.send_response(200);s.send_header('Content-Length',str(e-a+1));s.end_headers();b=open(D+'/140.mp4','rb').read()[a:e+1]
                    for i in range(0,len(b),1000):s.wfile.write(b[i:i+1000]);time.sleep(.7)
                    return
            if MODE=='LUPUS' and a and random.random()<.4:s.connection.shutdown(2);return
            return s.k(200,open(D+'/140.mp4','rb').read()[a:e+1],'audio/mp4')
        s.k(404)
if __name__=='__main__':
    siap();open('/tmp/srm.log','w').close();a=http.server.ThreadingHTTPServer(('127.0.0.1',8080),S);b=http.server.ThreadingHTTPServer(('127.0.0.1',8443),S);c=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER);c.load_cert_chain(D+'/s.pem',D+'/s.key');b.socket=c.wrap_socket(b.socket,server_side=True,do_handshake_on_connect=False);threading.Thread(target=a.serve_forever,daemon=True).start();print('siap',flush=True);b.serve_forever()
