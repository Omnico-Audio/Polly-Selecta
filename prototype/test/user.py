import asyncio
from playwright.async_api import async_playwright
import pathlib
PAGE = (pathlib.Path(__file__).resolve().parent.parent / 'dist' / 'index.html').as_uri()
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path='/usr/bin/google-chrome')
        ctx = await b.new_context(viewport={'width': 1280, 'height': 900}); pg = await ctx.new_page(); errs=[]
        pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto(PAGE); await pg.wait_for_timeout(400)
        name = lambda: pg.inner_text('#presetName')
        # 1) factory preset: edit, Write -> read-only dialog -> save as new
        await pg.click('#presetBtn'); await pg.fill('#pbQ', 'Seven and nine'); await pg.locator('#pbL [data-p]').first.click()
        box = await pg.locator('#cv').bounding_box(); await pg.mouse.click(box['x']+40, box['y']+24+5*36+18); await pg.wait_for_timeout(100)
        print('after edit:', await name())
        await pg.click('#write'); await pg.wait_for_timeout(100)
        print('dialog:', await pg.inner_text('#mTitle'), '|', await pg.input_value('#mName'))
        await pg.screenshot(path='/tmp/u1.png')
        await pg.click('#mOk'); await pg.wait_for_timeout(150); print('saved as:', await name(), '|', await pg.inner_text('#toast'))
        # 2) edit again, Write -> overwrite confirm; cancel first
        await pg.mouse.click(box['x']+60, box['y']+24+5*36+18)
        await pg.click('#write'); print('dialog 2:', await pg.inner_text('#mTitle')); await pg.click('#mCancel'); print('cancelled, still dirty:', await name())
        await pg.keyboard.press('Control+s'); await pg.wait_for_timeout(100); await pg.keyboard.press('Enter'); await pg.wait_for_timeout(150); print('after Ctrl+S+Enter:', await name())
        # 3) copy a factory preset
        await pg.click('#presetBtn'); await pg.fill('#pbQ', 'Bleed'); await pg.locator('#pbL [data-p]').first.click()
        await pg.click('#copy'); await pg.fill('#mName', 'My Bleed'); await pg.click('#mOk'); await pg.wait_for_timeout(150); print('copy:', await name())
        # 4) User list, Init, delete
        await pg.click('#presetBtn'); await pg.click('[data-g=user]'); await pg.wait_for_timeout(100)
        print('user list:', await pg.eval_on_selector_all('#pbL .urow b', 'els=>els.map(e=>e.textContent)'))
        await pg.screenshot(path='/tmp/u2.png')
        await pg.locator('[data-del]').first.click(); print('del dialog:', await pg.inner_text('#mTitle')); await pg.click('#mOk'); await pg.wait_for_timeout(100)
        print('after delete:', await pg.eval_on_selector_all('#pbL .urow b', 'els=>els.map(e=>e.textContent)'))
        await pg.locator('#pbL [data-p]').first.click(); await pg.wait_for_timeout(100); print('init loaded:', await name(), '| hits:', await pg.evaluate("[...document.querySelectorAll('.lane.empty')].length"))
        # 5) persistence across reload
        await pg.reload(); await pg.wait_for_timeout(400); await pg.click('#presetBtn'); await pg.click('[data-g=user]')
        print('after reload:', await pg.eval_on_selector_all('#pbL .urow b', 'els=>els.map(e=>e.textContent)'))
        print(errs or 'no page errors'); await b.close()
asyncio.run(main())
