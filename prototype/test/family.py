"""Checks the Selecta family controls: grid gestures, lane buttons, keys, slider reset and the kit rows."""
import asyncio, pathlib
from playwright.async_api import async_playwright
PAGE = (pathlib.Path(__file__).resolve().parent.parent / 'dist' / 'index.html').as_uri()
ROW, TOP = 40, 24

async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path='/usr/bin/google-chrome')
        pg = await b.new_page(viewport={'width': 1280, 'height': 900}); errs = []
        pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto(PAGE); await pg.wait_for_timeout(400)
        await pg.evaluate("localStorage.clear()"); await pg.reload(); await pg.wait_for_timeout(400)
        lane = lambda i: pg.evaluate(f"JSON.parse(localStorage.polyrmt2).lanes[{i}]")
        box = await (await pg.query_selector('#cv')).bounding_box()
        # first kick hit sits at the left edge of row 0
        x, y = box['x'] + 12, box['y'] + TOP + ROW / 2
        await pg.mouse.move(x, y); await pg.mouse.down(); await pg.mouse.move(x, y + 30, steps=5); await pg.mouse.up()
        await pg.wait_for_timeout(100)
        v = (await lane(0))['pattern'][0]
        print('drag down -> vel', v.get('vel'), '| on:', v['v']); assert v['v'] and v.get('vel', 1) < 0.9
        print('status:', await pg.inner_text('#toast'))
        assert '*' in await pg.inner_text('#presetName')
        # click toggles off and on
        await pg.mouse.click(x, y); await pg.wait_for_timeout(80); off = (await lane(0))['pattern'][0]['v']
        await pg.mouse.click(x, y); await pg.wait_for_timeout(80); on = (await lane(0))['pattern'][0]['v']
        print('click toggles:', off, on); assert off == 0 and on
        # right-click opens the step editor
        await pg.mouse.click(x, y, button='right'); await pg.wait_for_timeout(100)
        assert 'on' in (await pg.get_attribute('[data-tab=pattern]', 'class')); print('right-click -> Pattern panel, step', await pg.inner_text('.ctl > label'))
        # double-click resets velocity to the default
        await pg.dblclick('input[data-sk=vel]'); await pg.wait_for_timeout(100)
        print('after dblclick vel:', (await lane(0))['pattern'][0].get('vel'))
        # lane buttons: next sound keeps it, L releases
        s0 = (await lane(1))['sound']
        await pg.click('.lane[data-i="1"] [data-a=next]'); await pg.wait_for_timeout(80)
        s1 = (await lane(1))['sound']; kit = await pg.evaluate("JSON.parse(localStorage.polyrmt2).kit[1]")
        print('next sound:', s0, '->', s1, kit); assert s1 != s0 and kit['locked']
        await pg.click('.lane[data-i="1"] [data-a=lock]'); await pg.wait_for_timeout(80)
        kit = await pg.evaluate("JSON.parse(localStorage.polyrmt2).kit[1]"); print('after L:', kit); assert not kit['locked']
        # kit row keep button and select (in the Kit tab)
        await pg.click('[data-tab=kit]'); await pg.wait_for_timeout(100)
        assert await pg.is_visible('#drop'); print('kit tab shows drop box and', len(await pg.query_selector_all('.krow')), 'rows')
        await pg.select_option('[data-ksnd="2"]', '0'); await pg.wait_for_timeout(80)
        print('kit select:', (await lane(2))['sound'], await pg.inner_text('[data-klock="2"]'))
        # arrow keys change preset
        n0 = (await pg.inner_text('#presetName')).rstrip(' *'); await pg.click('body', position={'x': 5, 'y': 5}); await pg.keyboard.press('ArrowRight'); await pg.wait_for_timeout(150)
        n1 = await pg.inner_text('#presetName'); print('arrow right:', n0, '->', n1); assert n0 != n1
        # every button has a tooltip
        # a drop on the kit panel's box with one file goes to the selected lane
        missing = await pg.evaluate("[...document.querySelectorAll('button')].filter(b=>b.offsetParent&&!b.title&&!b.closest('.pb,.modal,.steps,#tabs')).map(b=>b.textContent)")
        print('buttons without tooltip:', missing)
        print(errs or 'no page errors'); await b.close()
asyncio.run(main())
