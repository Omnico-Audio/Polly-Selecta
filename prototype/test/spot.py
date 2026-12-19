import asyncio
from playwright.async_api import async_playwright
import pathlib
PAGE = (pathlib.Path(__file__).resolve().parent.parent / 'dist' / 'index.html').as_uri()
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--autoplay-policy=no-user-gesture-required'])
        pg = await b.new_page(viewport={'width': 1280, 'height': 900}); errs=[]
        pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto(PAGE); await pg.wait_for_timeout(400)
        async def load(q):
            await pg.click('#presetBtn'); await pg.fill('#pbQ', q); await pg.locator('#pbL [data-p]').first.click()
            if not await pg.locator('#pb').is_hidden(): await pg.keyboard.press('Escape')
        await load('Gagaku'); await pg.select_option('#win','2'); await pg.click('#vGrid'); await pg.wait_for_timeout(300)
        await pg.screenshot(path='/tmp/d1.png', clip={'x':0,'y':0,'width':1280,'height':760})
        await load('quintillo'); await pg.select_option('#win','1'); await pg.wait_for_timeout(300)
        await pg.screenshot(path='/tmp/d2.png', clip={'x':0,'y':120,'width':1280,'height':340})
        await load('Rhythmicon'); await pg.click('#vCircle'); await pg.click('#play'); await pg.wait_for_timeout(1500)
        await pg.screenshot(path='/tmp/d3.png', clip={'x':0,'y':120,'width':1280,'height':340})
        print(errs or 'no page errors'); await b.close()
asyncio.run(main())
