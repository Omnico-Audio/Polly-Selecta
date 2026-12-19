import asyncio
from playwright.async_api import async_playwright
import pathlib
PAGE = (pathlib.Path(__file__).resolve().parent.parent / 'dist' / 'index.html').as_uri()
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--autoplay-policy=no-user-gesture-required'])
        pg = await b.new_page(viewport={'width': 1280, 'height': 900})
        errs = []
        pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.add_init_script("""window.__starts=[];const o=AudioBufferSourceNode.prototype.start;AudioBufferSourceNode.prototype.start=function(t){window.__starts.push([t,this.buffer.length]);return o.apply(this,arguments)};""")
        await pg.goto(PAGE); await pg.wait_for_timeout(500)
        res = {}
        for i, name in enumerate(await pg.evaluate('PolyPresets.PRESETS.map(p=>p.name)')):
            await pg.select_option('#preset', str(i)); await pg.wait_for_timeout(100)
            await pg.evaluate('window.__starts=[]')
            await pg.click('#play'); await pg.wait_for_timeout(3000); await pg.click('#play')
            st = await pg.evaluate('window.__starts')
            ts = sorted(x[0] for x in st)
            res[name] = (len(st), round(ts[-1]-ts[0],2) if ts else 0)
        for k,v in res.items(): print(f'{k:24} hits={v[0]:4} span={v[1]}s')
        await pg.select_option('#preset', '1'); await pg.click('#vCircle'); await pg.click('#play'); await pg.wait_for_timeout(1500)
        await pg.screenshot(path='/tmp/a1.png')
        await pg.select_option('#preset', '6'); await pg.click('#vGrid'); await pg.select_option('#win','8'); await pg.click('[data-tab=meter]'); await pg.wait_for_timeout(1500)
        await pg.screenshot(path='/tmp/a2.png')
        print(errs or 'no page errors')
        await b.close()
asyncio.run(main())
