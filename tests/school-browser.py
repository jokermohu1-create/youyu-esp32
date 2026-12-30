"""Exercise the real single-file preview with a fresh browser profile."""
from pathlib import Path
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[1]
with sync_playwright() as pw:
    browser=pw.chromium.launch(channel="msedge",headless=True)
    page=browser.new_page(viewport={'width':360,'height':800})
    page.set_default_timeout(6000)
    errors=[]
    page.on('pageerror',lambda err:errors.append(str(err)))
    page.goto((root/'web/preview.html').as_uri())
    def ready():
        page.wait_for_function("typeof api!=='undefined' && !!api && !document.getElementById('openStudio').disabled")
    ready()
    assert page.evaluate('api.school()')==67
    page.evaluate("localStorage.setItem('reef-fish-v1',JSON.stringify([Array(350).fill(0x3999),null,null]))")
    page.reload()
    ready()
    assert page.evaluate('api.customSlots()')==1
    for width in (320,360,1180):
        page.set_viewport_size({'width':width,'height':800})
        assert page.evaluate('document.body.scrollWidth<=innerWidth')
        for row,size in [('fishCount',5),('fishStyle',6),('fishBed',6)]:
            buttons=page.locator('#'+row+' button')
            assert buttons.count()==size
            for i in range(size):
                buttons.nth(i).click()
                assert buttons.nth(i).get_attribute('aria-pressed')=='true'
    assert page.evaluate('api.resident()')==5
    assert page.locator('#fishBed button[aria-pressed=true]').count()==1
    assert not page.is_checked('#showArt')
    page.set_viewport_size({'width':360,'height':800})
    page.click('#fishCount button:first-child')
    page.click('#openStudio')
    page.locator('#studio .slots button').nth(4).click()
    page.click('#clearFish')
    page.locator('#artBoard').click(position={'x':100,'y':70})
    page.click('#releaseFish')
    assert page.evaluate('api.school()')==365
    assert page.evaluate('api.customSlots()')==17
    saved=page.evaluate("JSON.parse(localStorage.getItem('reef-fish-v2'))")
    assert len(saved)==5 and saved[0]==[0x3999]*350 and any(saved[4])
    page.click('#fishStyle button:nth-child(2)')
    assert not page.is_checked('#showArt')
    page.click('#fishStyle button:last-child')
    page.check('#showArt')
    page.click('#fishCount button:first-child')
    page.reload()
    ready()
    assert page.evaluate('api.school()')==361
    assert page.evaluate('api.customSlots()')==17
    page.click('#fishCount button:last-child')
    assert page.is_checked('#showArt') and page.evaluate('api.school()')==365
    assert page.evaluate("JSON.parse(localStorage.getItem('reef-fish-v2'))")==saved
    page.click('#openStudio')
    with page.expect_download() as event:
        page.click('#saveBoard')
    file=event.value
    assert file.suggested_filename=='fish_art.h'
    body=file.path().read_text(encoding='utf-8')
    assert 'TANK_INITIAL_SCHOOL 365' in body and 'tankArt[5][350]' in body
    assert '0x3999' in body and '0x%04x'%max(saved[4]) in body
    page.click('#discard')
    page.uncheck('#showArt')
    page.click('#fishCount button:first-child')
    page.click('#openStudio')
    with page.expect_download() as event:
        page.click('#saveBoard')
    hidden=event.value.path().read_text(encoding='utf-8')
    assert 'TANK_INITIAL_SCHOOL 873' in hidden and '0x%04x'%max(saved[4]) in hidden
    page.click('#discard')
    # The former layout 8 should become empty, preserving other preferences.
    page.evaluate("localStorage.setItem('reef-layout-v1',String(1024+512+40+1))")
    page.reload()
    ready()
    assert page.evaluate('api.resident()===0 && api.customSlots()===17 && api.school()===553')
    assert not page.is_checked('#showArt')
    page.click('#fishBed button:nth-child(4)')
    page.click('#fishCount button:last-child')
    page.check('#showArt')
    page.click('#act')
    page.reload()
    ready()
    assert page.evaluate('api.resident()===3 && api.school()===237 && api.customSlots()===17')
    assert page.is_checked('#showArt')
    page.click('#openStudio')
    with page.expect_download() as event:
        page.click('#saveBoard')
    assert 'TANK_INITIAL_SCHOOL 237' in event.value.path().read_text('utf-8')
    page.click('#discard')
    page.click('#fishBed button:nth-child(2)')
    page.locator('.scenes button').nth(1).click()
    assert page.evaluate("JSON.parse(localStorage.getItem('reef-fish-v2'))")==saved
    page.evaluate("location.hash='seabed'")
    page.wait_for_function("api.currentScene()===0 && api.resident()===5")
    assert page.locator('#fishBed button:last-child').get_attribute('aria-pressed')=='true'
    page.click('#pause')
    paused=page.evaluate("canvas.toDataURL()")
    page.wait_for_timeout(210)
    assert page.evaluate("canvas.toDataURL()")==paused
    page.click('#pause')
    page.wait_for_function("frame => canvas.toDataURL()!==frame",arg=paused)
    print('Seabed, pause/resume, old layout restore, links, artwork and exported initial layout passed')
    assert not errors,errors
    print('All school controls at 320/360/1180, v1 migration, drawing slot 5, hide/reload/restore and board export passed')
    browser.close()
