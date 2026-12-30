"""Exercise the shipped mobile page against the C++ command handler, never a device."""
from pathlib import Path
from tempfile import TemporaryDirectory
import json, os, secrets, subprocess
from playwright.sync_api import sync_playwright
import cv2
import numpy as np

root=Path(__file__).resolve().parents[1]
out=Path(os.environ["LOCALAPPDATA"])/"CyberTankToolchain"/"youyu-public-phone"
out.mkdir(parents=True,exist_ok=True)
mobile=(root/'firmware/CyberTank/phone_page.h').read_text('utf-8').split('R"TANKPAGE(')[1].split(')TANKPAGE"')[0]

def check_qr(exe):
    # Synthetic in-memory matrices, never a password, frame or log from the board.
    key=secrets.token_hex(8)
    numeric=''.join(secrets.choice('0123456789') for _ in range(9))
    for content,manual in [('WIFI:T:WPA;S:Youyu-Desk;P:'+key+';;',key),
                           ('WIFI:T:WPA;S:Youyu-Desk;P:'+numeric+';;','Youyu-Desk'),
                           ('http://192.168.4.1/','')]:
        params=cv2.QRCodeEncoder_Params()
        params.correction_level=cv2.QRCodeEncoder_CORRECT_LEVEL_M
        raw=cv2.QRCodeEncoder_create(params).encode(content)
        y,x=np.where(raw==0)
        cells=raw[y.min():y.max()+1,x.min():x.max()+1]
        n=len(cells)
        assert 21<=n<=33
        payload=str(n)+'\n'+''.join('1' if not b else '0' for b in cells.flat)+'\n'+manual
        for v in range(16):
            bits=subprocess.check_output([exe,str(v)],input=payload.encode())
            frame=np.frombuffer(bits,dtype=np.uint8).reshape(240,240)
            if v&4:frame=frame[:,::-1]
            if v&8:frame=frame[::-1,:]
            frame=np.rot90(frame,v&3)
            if v==0:original=frame
            assert np.array_equal(frame,original)
        bw=((original==49)*255).astype('uint8')
        assert cv2.QRCodeDetector().detectAndDecode(bw)[0]==content
        print(f'{n} modules, full pairing frame decoded and 16 transforms matched')

def check_ui(peer):
    with sync_playwright() as pw:
        b=pw.chromium.launch(channel="msedge",headless=True)
        p=b.new_page(viewport={'width':390,'height':844},has_touch=True, is_mobile=True,device_scale_factor=1,timezone_id='Asia/Shanghai')
        p.set_default_timeout(5400)
        faults=[];log=[];fail=[]
        p.on('pageerror',lambda e:faults.append(str(e)))
        def route(rt):
            req=rt.request
            if req.url=='http://device.test/':
                rt.fulfill(content_type="text/html; charset=utf-8",body=mobile)
                return
            if req.url!='http://device.test/tank':
                rt.fulfill(status=404)
                return
            assert req.headers['x-tank']=='local'
            cmd=req.post_data or ''
            auto=req.headers.get('x-tank-auto','0')
            log.append((cmd,auto))
            peer.stdin.write(auto+cmd+'\n');peer.stdin.flush()
            resp=peer.stdout.readline().strip()
            if fail:
                fail.pop()
                rt.abort()
            elif resp=='409':rt.fulfill(status=409)
            else:rt.fulfill(content_type='application/json',body=resp)
        p.route('**/*',route)
        def ready():
            p.wait_for_function('online && !pending && !queued')
        def tap(css):
            p.tap(css);ready()
        def tab(n):tap('nav button:nth-child('+str(n)+')')
        def shot(name):p.screenshot(path=str(out/(name+'.png')))
        def select(sel,i):
            p.select_option('#'+sel,index=i);ready()
        p.goto('http://device.test/');ready()
        assert p.evaluate('data[17]===1') and len(log)==2 and log[-1][1]=='1'
        assert log[-1][0].startswith('time '+p.evaluate("new Date().toLocaleDateString('sv-SE')"))
        shot('home')
        for w in [320,360,390,430,768]:
            p.set_viewport_size({"width":w,"height":760})
            for i in [2,3,4,1]:
                tab(i)
                assert p.evaluate('document.documentElement.scrollWidth<=innerWidth')
            assert p.locator('#feed').is_visible()
        p.set_viewport_size({"width":390,"height":844})
        for _ in range(2):tap('#plus')
        assert p.evaluate('data[6]===5') and p.is_disabled('#plus')
        select('style',5);select('sea',2);select('bottom',5)
        shot('dusk')
        select('fish',0);assert p.is_disabled('#minus')
        tap('#feed');assert p.inner_text('#msg')=='已投喂'
        canvas=p.locator('#pad').bounding_box()
        x,y=canvas['x']+50,canvas['y']+75
        sid=p.context.new_cdp_session(p)
        def touch(typ,pts):sid.send('Input.dispatchTouchEvent',{'type':typ,'touchPoints':pts})
        touch('touchStart',[dict(x=x,y=y)])
        touch('touchMove',[dict(x=x+170,y=y+38)])
        p.wait_for_timeout(280);touch('touchEnd',[])
        p.wait_for_function("!pending&&!guideCmd")
        assert any(s[0]=='lure off' for s in log)
        assert len(set(a for a,_ in log if a.startswith('lure ') and a!='lure off'))>=2
        tab(3);tap('#trial');assert p.evaluate('data[1]===1 && data[5]===1')
        p.wait_for_timeout(1100);shot('focus')
        tab(1);assert p.is_visible('footer')
        tap('#mini');tap('#hold');assert p.evaluate('data[1]===2')
        tap('#hold');assert p.evaluate('data[1]===1')
        tab(2)
        for i in range(1,9):
            tab(2);tap(f'#modes button:nth-child({i})')
            assert p.evaluate('data[0]')==i-1
            if i==3:shot('scenes')
            if i==6:
                p.fill('#word','开会');tap('#send')
                assert p.input_value('#word')==''
            if i==8:
                select('wind',4);tap('#show')
                assert p.evaluate('data[4]===4')
        tab(4);tap('#eco');assert p.evaluate('data[15]===0')
        tap('#sync');assert log[-1][1]=='0' and log[-1][0].startswith('time ')
        shot('settings');tab(1)
        fail.append(True)
        p.tap('#feed');p.wait_for_selector('#lost')
        shot('retry')
        ready()
        assert len([a for a,v in log if a=='act'])==2
        assert len([a for a,v in log if a.startswith('time ') and v=='1'])==2
        assert p.evaluate('data[6]===1 && data[15]===0')
        p.wait_for_timeout(4100);ready()
        assert len([a for a,v in log if a.startswith('time ') and v=='1'])==2
        assert not faults,faults
        print('Mobile widths, local auto time, touch, feeding, styles, scenes, focus, eco, dropped reply and reconnect passed')
        demo=b.new_page(viewport={'width':1120,'height':870})
        demo.set_default_timeout(4500)
        demo.on('pageerror',lambda e:faults.append(str(e)))
        demo.on('request',lambda req:faults.append('unexpected network request') if req.url.startswith('http') else None)
        demo.goto((root/'phone.html').as_uri())
        control=demo.frames[1]
        control.wait_for_function('online && !pending')
        assert '离线预览' in control.inner_text('#status')
        control.click('#feed');control.click('#plus');control.select_option('#bottom',index=5)
        control.wait_for_function('data[6]===4 && data[8]===5')
        control.click('nav button:nth-child(3)');control.click('#trial')
        control.wait_for_function('data[1]===1 && data[5]===1')
        control.click('nav button:first-child')
        control.wait_for_function('data[0]===0 && data[1]===1')
        assert not faults,faults
        print('Offline phone preview, scene changes during focus and network isolation passed')
        b.close()

with TemporaryDirectory() as tmp:
    exe=str(Path(tmp)/'phone-test.exe')
    subprocess.run(['g++.exe','-std=c++11','-Wall','-Wextra','-Werror',str(root/'tests/phone-host.cpp'),'-o',exe],check=True)
    check_qr(exe)
    with subprocess.Popen([exe],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True) as proc:
        try:check_ui(proc)
        finally:proc.stdin.close()
