"""Browser regression for the local preview and a simulated phone endpoint."""
from pathlib import Path
import json, os
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[1]
out=Path(os.environ["LOCALAPPDATA"])/"CyberTankToolchain"/"youyu-public-desk"
out.mkdir(parents=True,exist_ok=True)
with sync_playwright() as pw:
    b=pw.chromium.launch(channel="msedge",headless=True)
    p=b.new_page(viewport={'width':360,'height':804})
    p.set_default_timeout(4500)
    errors=[]
    p.on('pageerror',lambda err:errors.append(str(err)))
    p.goto((root/'web/preview.html').as_uri())
    p.wait_for_function("typeof api!=='undefined' && !!api")
    def scene(i):
        p.locator('.scenes button').nth(i).click()
        assert p.evaluate("api.currentScene()")==i
        assert p.evaluate("document.documentElement.scrollWidth<=innerWidth")
    for n in range(8):scene(n)
    p.select_option('#weather',index=5)
    assert p.evaluate("api.settings()>>11&7")==5
    p.click('#act');assert p.evaluate("api.settings()>>11&7")==6
    scene(4);p.click('#act');assert p.evaluate('api.storyIndex()')==1
    scene(5)
    p.fill('#worry','开会 加班')
    p.select_option('#effect',index=1)
    p.press('#worry','Enter')
    assert p.evaluate('api.shredding()')==1 and not p.input_value('#worry')
    assert '开会' not in p.evaluate('JSON.stringify(localStorage)')
    p.screenshot(path=str(out/'shred.png'),full_page=True)
    scene(6)
    assert p.evaluate("!new Uint8Array(api.memory.buffer,api.paper(),240).some(Boolean)")
    p.click('#demo');assert p.evaluate('api.phase()')==1
    p.click('#act');assert p.evaluate('api.phase()')==2
    remain=p.evaluate('api.remaining()')
    p.wait_for_timeout(190)
    assert p.evaluate('api.remaining()')==remain
    p.reload();p.wait_for_function("typeof api!=='undefined' && !!api")
    assert p.evaluate('api.remaining()')==remain
    p.click('#act');scene(1)
    p.evaluate('focusStamp-=25000;draw()')
    assert p.evaluate('api.phase()')==3
    p.click('#gardenBadge')
    p.screenshot(path=str(out/'focus.png'),full_page=True)
    p.evaluate('focusStamp-=5000;draw()')
    assert p.evaluate('api.phase()===5 && !api.flowers()')
    p.click('#act')
    assert p.evaluate('api.phase()===1 && !api.demoMode() && api.remaining()>1499000')
    scene(0)
    p.click('#openStudio');p.wait_for_timeout(150)
    p.evaluate('focusStamp-=1500000;tickFocus()')
    p.keyboard.press('Escape')
    assert p.evaluate('api.flowers()===1 && api.phase()===3')
    p.click('#gardenBadge');p.click('#clearTimer')
    assert p.evaluate('api.phase()===0 && api.remaining()===1500000 && api.flowers()===1')
    scene(7)
    p.set_viewport_size({'width':320,'height':700})
    for n in range(8):scene(n)
    p.evaluate('flowerDay="2001-1-1";tickFocus()')
    assert p.evaluate('api.flowers()===0')
    scene(5)
    for style in range(5):
        p.select_option('#effect',index=style)
        p.fill('#worry','烦恼')
        p.click('#act')
        assert p.evaluate('api.shredding()===1 && api.pageFrame(5000)>0 && !api.shredding()')
        p.evaluate('draw()')
    print('Eight modes, 320 and 360 CSS px, focus across scenes, studio, pause, reload, demo, reset, text disposal passed')
    mobile=(root/'firmware/CyberTank/phone_page.h').read_text('utf-8').split('R"TANKPAGE(')[1].split(')TANKPAGE"')[0]
    phone=b.new_page(viewport={'width':360,'height':740})
    phone.on('pageerror',lambda err:errors.append(str(err)))
    requests=[]
    state=[0,0,1500,0,0,0,3,0,1,1,4,1,0,-1,1,1,0,0]
    def fake(route):
        if route.request.url.endswith('/tank'):
            assert route.request.headers['x-tank']=='local'
            cmd=route.request.post_data or ''
            requests.append(cmd)
            # Echo settings as the board does, including on subsequent status polls.
            name,_,value=cmd.partition(' ')
            if name in ('fish','style','bottom','sea'):
                state[{'fish':6,'style':7,'bottom':8,'sea':10}[name]]=int(value)
            if name=='art':state[9]=int(value=='on')
            if name=='scene':state[0]=int(value)-1
            if name=='tour':state[13]=0 if value=='on' else -1
            if name=='lure':state[13]=-1
            state[14]=1 if state[13]>=0 or state[10]==4 else state[10]
            route.fulfill(status=200,content_type='application/json',body=json.dumps(state))
        else:route.fulfill(status=200,content_type="text/html; charset=utf-8",body=mobile)
    phone.route('http://device.test/**',fake)
    phone.goto('http://device.test/')
    phone.wait_for_function('!pending')
    for key in ('fish','style','bottom'):
        phone.select_option('#'+key,index=4 if key=='fish' else 5)
        phone.wait_for_function('!pending')
        assert key+' 5' in requests,requests
    assert phone.locator('#bottom option').count()==6
    for n in range(6):
        phone.select_option('#bottom',index=n)
        phone.wait_for_function('!pending')
        assert 'bottom '+str(n) in requests
    phone.uncheck('#art')
    phone.wait_for_function('!pending')
    assert 'art off' in requests and not phone.is_checked('#art'),requests
    phone.select_option('#sea',index=3)
    phone.wait_for_function('!pending')
    assert 'sea 3' in requests
    phone.click('#tour');phone.wait_for_function('!pending')
    assert 'tour on' in requests and phone.inner_text('#tour')=='退出演示'
    phone.click('#tour');phone.wait_for_function('!pending')
    assert 'tour off' in requests and phone.inner_text('#tour')=='演示 36 秒'
    phone.evaluate('window.scrollTo(0,0)')
    rect=phone.locator('#pad').bounding_box()
    phone.mouse.move(rect['x']+12,rect['y']+14);phone.mouse.down()
    phone.mouse.move(rect['x']+126,rect['y']+54,steps=4)
    phone.wait_for_timeout(330);phone.mouse.up()
    phone.wait_for_timeout(340)
    assert len(set(s for s in requests if s.startswith('lure ') and len(s)==12))>=2
    assert 'lure off' in requests and phone.locator('#pad #orb').is_hidden()
    assert phone.locator('#sea').evaluate('el=>el.selectedIndex')==3 and not phone.is_checked('#art')
    phone.click('nav button:nth-child(2)')
    phone.click('#modes button:nth-child(6)')
    phone.fill('#word','开会')
    phone.select_option('#effect',index=4)
    phone.click('#send')
    phone.wait_for_function('!pending')
    assert any(len(v)==486 and v.startswith('ink 4 ') and any(bytes.fromhex(v[6:])) and '开会' not in v for v in requests)
    assert not phone.input_value('#word')
    phone.click('nav button:nth-child(3)')
    phone.click('#trial');phone.wait_for_function('!pending')
    phone.click('nav button:nth-child(4)')
    phone.click('#sync');phone.wait_for_function('!pending')
    assert 'focus demo' in requests and any(v.startswith('time ') for v in requests)
    phone.screenshot(path=str(out/'remote.png'),full_page=True)
    assert not errors,errors
    print('Mock mobile control: UI, packed text, focus, clock actions passed (no hardware)')
    b.close()
