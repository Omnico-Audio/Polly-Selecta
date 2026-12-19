import asyncio
from playwright.async_api import async_playwright
import pathlib
PAGE = (pathlib.Path(__file__).resolve().parent.parent / 'dist' / 'index.html').as_uri()
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path='/usr/bin/google-chrome')
        pg = await b.new_page(viewport={'width': 1280, 'height': 900}); errs=[]
        pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto(PAGE); await pg.wait_for_timeout(400)
        for i in range(13):
            await pg.select_option('#preset', str(i)); await pg.wait_for_timeout(250)
            t=await pg.evaluate("performance.now()")
            print(await pg.inner_text('#fcFull'), '|', await pg.inner_text('#fcPart'))
        print(errs or 'no page errors'); await b.close()
asyncio.run(main())
