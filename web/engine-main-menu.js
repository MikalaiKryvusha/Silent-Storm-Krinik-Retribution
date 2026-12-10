// Present the menu data staged from the pinned engine and supplied game database.
// [TESTED: 2026-12-10 · root menu in Chromium · testcases/reports/2026-12-10_browser_main_menu.md]
const status = document.getElementById('status');

function place(element, rect, screen) {
  const [x, y, width, height] = rect;
  element.style.left = `${100 * x / screen[0]}%`;
  element.style.top = `${100 * y / screen[1]}%`;
  element.style.width = `${100 * width / screen[0]}%`;
  element.style.height = `${100 * height / screen[1]}%`;
}

async function showMainMenu() {
  try {
    const response = await fetch('./main-menu/layout.json');
    if (!response.ok) throw new Error(`Menu data request failed (${response.status})`);
    const { screen, logo, rows } = await response.json();
    const menu = document.createElement('main');
    menu.id = 'engine-main-menu';
    menu.setAttribute('aria-label', 'Silent Storm main menu');
    menu.style.aspectRatio = `${screen[0]} / ${screen[1]}`;

    for (const [index, layer] of logo.entries()) {
      const image = document.createElement('img');
      image.src = `./main-menu/${layer.src}`;
      image.alt = index === 0 ? 'Silent Storm' : '';
      image.className = 'engine-menu-logo';
      if (index > 0) image.classList.add('engine-menu-logo-active');
      place(image, layer.rect, screen);
      await image.decode();
      menu.append(image);
    }
    for (const row of rows) {
      const buttons = document.createElement('div');
      buttons.className = 'engine-menu-row';
      place(buttons, row.rect, screen);
      for (const item of row.items) {
        const button = document.createElement('button');
        button.type = 'button';
        button.dataset.command = item.command;
        button.textContent = item.caption;
        button.disabled = true;
        buttons.append(button);
      }
      menu.append(buttons);
    }
    document.body.append(menu);
    document.body.classList.add('engine-main-menu-visible');
    status.dataset.state = 'menu';
  } catch (error) {
    status.dataset.state = 'error';
    status.textContent = error.message;
  }
}

if (status.dataset.state === 'menu-loading') {
  void showMainMenu();
} else {
  window.addEventListener('kr-engine-main-menu', showMainMenu, { once: true });
}
