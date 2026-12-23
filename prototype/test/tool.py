"""Checks the Groups builder (Tool grammar) and the "Twos and threes" collection in the browser."""
import asyncio, pathlib
from playwright.async_api import async_playwright
PAGE = (pathlib.Path(__file__).resolve().parent.parent / 'dist' / 'index.html').as_uri()

async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path='/usr/bin/google-chrome')
        pg = await b.new_page(viewport={'width': 1280, 'height': 900}); errs = []
        pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto(PAGE); await pg.wait_for_timeout(400)
        await pg.evaluate("localStorage.clear()"); await pg.reload(); await pg.wait_for_timeout(400)
        lane = lambda i: pg.evaluate(f"JSON.parse(localStorage.polyrmt2).lanes[{i}]")
        # every preset in the collection loads and realigns later than one bar
        await pg.click('#presetBtn'); await pg.wait_for_timeout(150)
        await pg.click('#pbS button:has-text("Twos and threes")'); await pg.wait_for_timeout(150)
        names = await pg.eval_on_selector_all('#pbL button b', 'els => els.map(e => e.textContent)')
        print('collection:', len(names), 'presets'); assert len(names) == 11
        await pg.keyboard.press('Escape')
        for i in range(len(names)):
            await pg.click('#presetBtn'); await pg.wait_for_timeout(80)
            await pg.click('#pbS button:has-text("Twos and threes")'); await pg.wait_for_timeout(80)
            await pg.click(f'#pbL button >> nth={i}'); await pg.wait_for_timeout(120)
            fc = await pg.inner_text('#fcFull')
            print(f'  {names[i][:44]:44} | {fc}')
            assert 'at bar' in fc and 'at bar 2,' not in fc
        # builder: an example, the readout, write and layer
        await pg.click('.lane[data-i="0"]'); await pg.click('[data-tab=rhythm]'); await pg.wait_for_timeout(100)
        await pg.click('[data-bex="2"]'); await pg.wait_for_timeout(100)
        ro = await pg.inner_text('#bRead'); print('readout:', ro); assert '5/8 + 7/8' in ro
        await pg.click('[data-act=build-write]'); await pg.wait_for_timeout(100)
        l0 = await lane(0); print('written: len', l0['len'], 'div', l0['div']); assert l0['len'] == 24 and l0['div'] == 4
        assert l0['pattern'][0]['v'] == 2 and l0['pattern'][0].get('pitch') == 12
        # typing updates the readout without writing; an error shows in the readout
        await pg.fill('input[data-bk=A]', '3 2 q'); await pg.wait_for_timeout(80)
        ro = await pg.inner_text('#bRead'); print('error readout:', ro); assert 'not a group' in ro
        assert (await lane(0))['len'] == 24
        await pg.fill('input[data-bk=A]', '3 2 2 2'); await pg.fill('input[data-bk=bars]', '1'); await pg.wait_for_timeout(80)
        await pg.click('[data-act=build-write]'); await pg.wait_for_timeout(100)
        await pg.click('[data-act=build-layer]'); await pg.wait_for_timeout(150)
        lanes = await pg.evaluate("JSON.parse(localStorage.polyrmt2).lanes.map(l => [l.name, l.len, (l.build||{}).A || ''])")
        layered = [x for x in lanes[1:] if x[2] == '3 3 3']
        print('layer:', layered, '| toast:', await pg.inner_text('#toast')); assert layered and layered[0][1] == 18
        # undo puts the layer back
        await pg.keyboard.press('Control+z'); await pg.wait_for_timeout(100)
        lanes = await pg.evaluate("JSON.parse(localStorage.polyrmt2).lanes.map(l => (l.build||{}).A || '')")
        print('after undo, layers:', lanes.count('3 3 3')); assert lanes.count('3 3 3') == 0
        print(errs or 'no page errors'); await b.close()
asyncio.run(main())
