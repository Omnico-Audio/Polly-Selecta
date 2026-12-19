import asyncio, json
from playwright.async_api import async_playwright
import pathlib
PAGE = (pathlib.Path(__file__).resolve().parent.parent / 'dist' / 'index.html').as_uri()
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--autoplay-policy=no-user-gesture-required'])
        pg = await b.new_page(viewport={'width': 1280, 'height': 1000}); errs=[]
        pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto(PAGE); await pg.wait_for_timeout(400)
        await pg.select_option('#preset', '0'); await pg.wait_for_timeout(200)
        hits = lambda: pg.evaluate("JSON.parse(localStorage.polyrmt).lanes.slice(0,8).map(l=>l.pattern.slice(0,l.len).filter(s=>s.v).length)")
        h0 = await hits()
        box = await pg.locator('#cv').bounding_box()
        # click in lane 6 (empty 'Clave') near bar start
        await pg.mouse.click(box['x']+20, box['y']+24+5*36+18); await pg.wait_for_timeout(150)
        h1 = await hits()
        await pg.keyboard.press('Control+z'); await pg.wait_for_timeout(150)
        h2 = await hits()
        print('grid click', h0[5], '->', h1[5], 'undo ->', h2[5])
        # phase twin on bell (lane 5)
        await pg.click('.lane[data-i="4"]'); await pg.click('[data-tab=tempo]'); await pg.click('[data-act=twin]'); await pg.wait_for_timeout(150)
        st = await pg.evaluate("JSON.parse(localStorage.polyrmt).lanes[5]")
        print('twin:', st['name'], st['tempo'], st['pan'])
        # converge flag at bar 5
        await pg.fill('#cvBar', '5'); await pg.click('#cvGo'); await pg.wait_for_timeout(300)
        print('after flag:', await pg.inner_text('#fcFull'))
        # morph slider on Afro Blue
        await pg.select_option('#preset', '2'); await pg.click('[data-tab=rhythm]'); await pg.wait_for_timeout(100)
        await pg.locator('[data-k="morph.amt"]').fill('1'); await pg.wait_for_timeout(100)
        print('morph', await pg.evaluate("JSON.parse(localStorage.polyrmt).lanes[0].morph"))
        # load a sample via the file input
        import struct, math
        n=22050; data=b''.join(struct.pack('<h', int(20000*math.sin(i/10)*math.exp(-i/4000))) for i in range(n))
        wav=b'RIFF'+struct.pack('<I',36+len(data))+b'WAVEfmt '+struct.pack('<IHHIIHH',16,1,1,44100,88200,2,16)+b'data'+struct.pack('<I',len(data))+data
        open('/tmp/test-hit.wav','wb').write(wav)
        await pg.click('.lane[data-i="6"]'); await pg.click('[data-tab=sound]')
        await pg.set_input_files('#file', '/tmp/test-hit.wav'); await pg.wait_for_timeout(800)
        print('loaded:', await pg.inner_text('.lane[data-i="6"] .nm'))
        # coincidence lane on Three clocks
        await pg.select_option('#preset', '0'); await pg.click('.lane[data-i="7"]'); await pg.click('[data-tab=meter]')
        await pg.check('[data-k=coincidence]'); await pg.wait_for_timeout(100)
        await pg.click('#jump'); await pg.click('#play'); await pg.wait_for_timeout(2500)
        await pg.screenshot(path='/tmp/i1.png')
        print(errs or 'no page errors'); await b.close()
asyncio.run(main())
