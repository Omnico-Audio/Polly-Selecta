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
        await pg.click('#presetBtn'); await pg.wait_for_timeout(200)
        await pg.click('[data-g=genre]'); await pg.wait_for_timeout(150)
        await pg.screenshot(path='/tmp/b1.png')
        # load every preset via 'All presets', toggling grid/circle, playing briefly
        await pg.click('[data-g=all]'); n = await pg.locator('#pbL [data-p]').count(); print('presets in browser', n)
        await pg.click('#play')
        for i in range(n):
            if await pg.locator('#pb').is_hidden(): await pg.click('#presetBtn'); await pg.click('[data-g=all]')
            await pg.locator('#pbL [data-p]').nth(i).click(); await pg.wait_for_timeout(60)
        await pg.wait_for_timeout(300)
        # nested tuplets
        if await pg.locator('#pb').is_hidden(): await pg.click('#presetBtn')
        await pg.fill('#pbQ', 'Triplet of 5'); await pg.locator('#pbL [data-p]').first.click()
        await pg.keyboard.press('Escape'); await pg.select_option('#win', '1'); await pg.click('#vGrid')
        await pg.click('[data-tab=pattern]'); await pg.wait_for_timeout(1200)
        await pg.screenshot(path='/tmp/b2.png')
        await pg.click('#presetBtn'); await pg.fill('#pbQ', 'last call'); await pg.locator('#pbL [data-p]').first.click()
        await pg.keyboard.press('Escape'); await pg.select_option('#win', '8'); await pg.wait_for_timeout(1500)
        await pg.screenshot(path='/tmp/b3.png')
        print(errs or 'no page errors'); await b.close()
asyncio.run(main())
