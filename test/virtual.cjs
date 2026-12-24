// SPDX-License-Identifier: GPL-3.0-only
const { chromium } = require("playwright-core");
const assert = require("node:assert/strict");
(async () => {
  const browser = await chromium.launch({
    executablePath: process.env.CHROME_BIN || "/usr/bin/google-chrome",
    chromiumSandbox: true,
  });
  try {
    const p = await browser.newPage({ viewport: { width: 1200, height: 900 } });
    p.setDefaultTimeout(3500);
    const errors = [];
    p.on("pageerror", (e) => errors.push(e.message));
    p.on("console", (e) => {
      if (e.type() === "error") errors.push(e.text());
    });
    await p.goto(process.argv[2]);
    const shown = async (value) =>
      p
        .locator("#value")
        .filter({ hasText: new RegExp("^" + value.replace(".", "\\.") + "$") })
        .waitFor();
    const key = (k) => p.click('[data-action="' + k + '"]');
    const claim = async () => {
      await key("menu");
      await shown("Locomotive");
      await p.click("#dial");
      await shown("Locomotive 77");
      await p.click("#dial");
      await shown("0%");
    };
    await shown("No control");
    await claim();
    const b = await p.locator("#dial").boundingBox();
    await p.mouse.move(b.x + b.width / 2, b.y + b.height / 2);
    await p.mouse.down();
    await p.mouse.move(b.x + b.width / 2, b.y + b.height / 2 - 49);
    await p.mouse.up();
    await shown("10%");
    await key("left");
    await key("lever");
    await p.locator("#slots .on").filter({ hasText: "F2" }).waitFor();
    if (process.env.PREVIEW)
      await p.screenshot({ path: process.env.PREVIEW, fullPage: true });
    await p
      .locator("#slots .on")
      .filter({ hasText: "F2" })
      .waitFor({ state: "hidden" });
    await shown("10%");
    await p.click("#dial");
    await shown("0%");
    await key("turn -1");
    await shown("-2.5%");
    await p.keyboard.press("Escape");
    await shown("No control");
    assert.equal(await p.locator("#slots .on").count(), 0);
    await p.selectOption("#mode", "1");
    await p.fill("#step", "50");
    await p.fill("#limit", "120");
    await p.selectOption("#left", "2");
    await p.click("button[type=submit]");
    await p.locator("#reverse").waitFor();
    await p.setViewportSize({ width: 360, height: 800 });
    assert.ok(
      await p.evaluate(
        () => document.documentElement.scrollWidth <= innerWidth,
      ),
    );
    await claim();
    await key("reverse");
    await key("turn 1");
    await shown("-5%");
    await key("left");
    await p.locator("#slots .on").filter({ hasText: "F2" }).waitFor();
    await p.keyboard.press("Shift+ArrowRight");
    await shown("-12%");
    await p
      .locator("#state")
      .filter({ hasText: "EXPIRED" })
      .waitFor({ timeout: 33000 });
    await key("turn 1");
    await shown("No control");
    await key("stop");
    await p.click("button[type=reset]");
    await p.click("button[type=submit]");
    await p.locator("#reverse").waitFor({ state: "hidden" });
    assert.deepEqual(errors, []);
    console.log("Virtual handheld passed");
  } finally {
    await browser.close();
  }
})().catch((e) => {
  console.error(e);
  process.exitCode = 1;
});
