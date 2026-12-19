import asyncio, sys
from playwright.async_api import async_playwright
import pathlib
PAGE = (pathlib.Path(__file__).resolve().parent.parent / 'dist' / 'index.html').as_uri()
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path='/usr/bin/google-chrome')
        for w,h,name in [(1280,900,'/tmp/c1.png'),(400,900,'/tmp/c2.png')]:
            pg = await b.new_page(viewport={'width': w, 'height': h}); errs=[]
            pg.on('pageerror', lambda e: errs.append(str(e)))
            await pg.goto(PAGE); await pg.wait_for_timeout(400)
            await pg.click('#presetBtn'); await pg.click('[data-g=set]'); await pg.click('[data-s="From the report"]'); await pg.wait_for_timeout(200)
            await pg.screenshot(path=name); print(errs or 'ok')
        await b.close()
asyncio.run(main())
