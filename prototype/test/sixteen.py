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
        await pg.click('#presetBtn'); await pg.click('[data-g=set]'); await pg.click('[data-s="Resolves in 16 bars"]')
        n = await pg.locator('#pbL [data-p]').count(); print('in collection', n)
        await pg.click('#play')
        for i in range(n):
            if await pg.locator('#pb').is_hidden():
                await pg.click('#presetBtn'); await pg.click('[data-g=set]'); await pg.click('[data-s="Resolves in 16 bars"]')
            await pg.locator('#pbL [data-p]').nth(i).click(); await pg.wait_for_timeout(250)
            print(' ', (await pg.inner_text('#presetName'))[:40].ljust(40), '|', await pg.inner_text('#fcFull'))
        await pg.select_option('#win', '8'); await pg.wait_for_timeout(800)
        await pg.screenshot(path='/tmp/s16.png', clip={'x':0,'y':0,'width':1280,'height':470})
        print(errs or 'no page errors'); await b.close()
asyncio.run(main())
