import asyncio
from playwright.async_api import async_playwright
import pathlib
PAGE = (pathlib.Path(__file__).resolve().parent.parent / 'dist' / 'index.html').as_uri()
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--autoplay-policy=no-user-gesture-required'])
        pg = await b.new_page(viewport={'width': 1280, 'height': 1000}); errs=[]
        pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto(PAGE); await pg.wait_for_timeout(500)
        await pg.click('.lane[data-i="0"]'); await pg.click('[data-tab=sound]')
        await pg.set_input_files('#file', ['/tmp/10 Bell.wav','/tmp/2 Snare.wav','/tmp/1 Kick.wav']); await pg.wait_for_timeout(900)
        print('toast:', await pg.inner_text('#toast'))
        rows = lambda: pg.eval_on_selector_all('.lane .ph', 'els=>els.map(e=>e.textContent)')
        print('after load:', (await rows())[:4])
        async def load(q):
            await pg.click('#presetBtn'); await pg.fill('#pbQ', q); await pg.locator('#pbL [data-p]').first.click()
            if not await pg.locator('#pb').is_hidden(): await pg.keyboard.press('Escape')
        await load('Detroit techno'); await pg.wait_for_timeout(200)
        print('after preset:', await pg.eval_on_selector_all('.lane .nm', 'els=>els.map(e=>e.textContent)'), (await rows())[:4])
        # real drag-and-drop onto grid row 6 (index 5)
        box = await pg.locator('#cv').bounding_box()
        await pg.evaluate("""async ([x,y]) => { const r = await fetch('data:audio/wav;base64,'); }""", [0,0]) if False else None
        data = open('/tmp/2 Snare.wav','rb').read()
        await pg.evaluate("""([bytes,x,y]) => { const f = new File([new Uint8Array(bytes)], 'Conga take.wav', {type:'audio/wav'}); const dt = new DataTransfer(); dt.items.add(f);
           const cv = document.getElementById('cv'); cv.dispatchEvent(new DragEvent('drop', {dataTransfer: dt, clientX: x, clientY: y, bubbles: true})); }""", [list(data), box['x']+200, box['y']+24+5*36+18])
        await pg.wait_for_timeout(800); print('drop toast:', await pg.inner_text('#toast')); print('row 6:', (await rows())[5])
        await pg.click('#play'); await pg.wait_for_timeout(1200)
        await pg.screenshot(path='/tmp/k1.png', clip={'x':0,'y':0,'width':1280,'height':460})
        print(errs or 'no page errors'); await b.close()
asyncio.run(main())
