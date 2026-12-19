import asyncio, sys
from playwright.async_api import async_playwright
import pathlib
PAGE = (pathlib.Path(__file__).resolve().parent.parent / 'dist' / 'index.html').as_uri()
URL = PAGE
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--autoplay-policy=no-user-gesture-required'])
        pg = await b.new_page(viewport={'width': 1280, 'height': 1100})
        errs = []
        pg.on('console', lambda m: errs.append(m.type + ': ' + m.text) if m.type in ('error', 'warning') else None)
        pg.on('pageerror', lambda e: errs.append('PAGEERROR: ' + str(e)))
        await pg.goto(URL); await pg.wait_for_timeout(800)
        await pg.click('#play'); await pg.wait_for_timeout(2500)
        await pg.screenshot(path='/tmp/s1.png')
        await pg.click('#vCircle'); await pg.wait_for_timeout(700)
        await pg.screenshot(path='/tmp/s2.png')
        for tab in ['pattern', 'rhythm', 'meter', 'tempo', 'sound', 'notes']:
            await pg.click(f'[data-tab={tab}]'); await pg.wait_for_timeout(150)
        await pg.click('[data-tab=pattern]')
        await pg.click('[data-step="2"]', button='right'); await pg.wait_for_timeout(100)
        await pg.select_option('[data-sk=sub]', '3'); await pg.wait_for_timeout(100)
        # every preset, both views
        n = await pg.evaluate('PolyPresets.PRESETS.length')
        for i in range(n):
            await pg.select_option('#preset', str(i)); await pg.wait_for_timeout(250)
            for tab in ['rhythm', 'meter', 'tempo']:
                await pg.click(f'[data-tab={tab}]')
            await pg.click('#vGrid' if i % 2 else '#vCircle'); await pg.wait_for_timeout(200)
        await pg.select_option('#preset', '10'); await pg.click('#vGrid'); await pg.click('[data-tab=tempo]')
        await pg.wait_for_timeout(2000)
        await pg.screenshot(path='/tmp/s3.png')
        await pg.click('#jump'); await pg.wait_for_timeout(1500)
        await pg.screenshot(path='/tmp/s4.png')
        await pg.set_viewport_size({'width': 400, 'height': 900}); await pg.wait_for_timeout(400)
        await pg.screenshot(path='/tmp/s5.png', full_page=True)
        print('fc:', await pg.inner_text('#fc'))
        print('\n'.join(errs) or 'no console errors')
        await b.close()
asyncio.run(main())
