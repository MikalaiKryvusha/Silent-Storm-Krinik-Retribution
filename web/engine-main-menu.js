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

function commandButton(item, disabled) {
  const button = document.createElement('button');
  button.type = 'button';
  button.dataset.command = item.command;
  button.textContent = item.caption;
  button.disabled = disabled;
  button.addEventListener('click', () => Module.ccall('kr_engine_menu_command', null, ['string'], [item.command]));
  return button;
}

async function showMainMenu() {
  try {
    const response = await fetch('./main-menu/layout.json');
    if (!response.ok) throw new Error(`Menu data request failed (${response.status})`);
    const { screen, logo, rows, sideRows, heroRows, presets, faceButtons, facePreview, sequenceBars } = await response.json();
    const menu = document.createElement('main');
    menu.id = 'engine-main-menu';
    menu.style.aspectRatio = `${screen[0]} / ${screen[1]}`;

    const logoImages = [];
    for (const [index, layer] of logo.entries()) {
      const image = document.createElement('img');
      image.src = `./main-menu/${layer.src}`;
      image.alt = index === 0 ? 'Silent Storm' : '';
      image.className = 'engine-menu-logo';
      if (index > 0) image.classList.add('engine-menu-logo-active');
      place(image, layer.rect, screen);
      await image.decode();
      logoImages.push(image);
    }
    function render(state) {
      const label = state.appearance ? 'Character appearance' : state.hero ? 'Character selection' :
        state.campaign ? 'Campaign options' : 'Silent Storm main menu';
      menu.setAttribute('aria-label', label);
      menu.dataset.side = state.sideRecord ?? 0;
      menu.dataset.difficulty = state.difficultyRecord ?? 0;
      menu.dataset.personage = state.personage ?? 0;
      menu.dataset.nationality = state.nationality ?? 0;
      menu.dataset.globalMap = state.globalMap ?? 0;
      menu.dataset.scenario = state.scenario ?? 0;
      menu.dataset.zone = state.zone ?? 0;
      menu.dataset.mission = state.mission ?? 0;
      menu.dataset.variant = state.variant ?? 0;
      menu.dataset.script = state.script ?? 0;
      const focused = document.activeElement?.dataset.command;
      menu.replaceChildren(...(state.campaign ? [] : logoImages));
      if (state.appearance) {
        const selected = presets[state.sideRecord].find(item =>
          item.personage === state.personage && item.nationality === state.nationality);
        const name = document.createElement('p');
        name.className = 'engine-hero-name';
        name.textContent = selected.caption;
        place(name, facePreview, screen);
        menu.append(name);
        for (const item of faceButtons) {
          const button = commandButton(item, item.command === 'customhead');
          button.className = 'engine-face-command';
          place(button, item.rect, screen);
          menu.append(button);
        }
      } else if (state.hero) {
        for (const item of presets[state.sideRecord]) {
          const button = commandButton(item, false);
          button.className = 'engine-hero-preset';
          button.setAttribute('aria-pressed', String(item.personage === state.personage && item.nationality === state.nationality));
          place(button, item.rect, screen);
          menu.append(button);
        }
      }
      for (const row of state.appearance ? [] : state.hero ? heroRows : state.campaign ? sideRows : rows) {
        const buttons = document.createElement('div');
        buttons.className = 'engine-menu-row';
        place(buttons, row.rect, screen);
        for (const item of row.items) {
          const disabled = state.hero ? item.command !== 'cancel' && !(item.command === 'play' && state.personage) :
            state.campaign ? item.command === 'next' && !state.side : item.command !== 'campaign';
          const button = commandButton(item, disabled);
          if (state.campaign && !state.hero && !['next', 'cancel'].includes(item.command)) {
            button.setAttribute('aria-pressed', String(item.command === state.side || item.command === state.difficulty));
          }
          buttons.append(button);
        }
        menu.append(buttons);
      }
      if (focused) {
        const focus = [...menu.querySelectorAll('button:enabled')];
        (focus.find(button => button.dataset.command === focused) || focus[0])?.focus();
      }
    }
    render({ campaign: false });
    window.addEventListener('kr-engine-menu-state', event => render(event.detail));
    window.addEventListener('kr-engine-intro-result', ({ detail }) => {
      const output = document.createElement('output');
      output.className = 'engine-intro-status';
      output.dataset.introState = detail.parsed ? 'parsed' : 'error';
      output.textContent = detail.parsed ? 'First mission script checked' : detail.error;
      menu.append(output);
    });
    window.addEventListener('kr-engine-enter-world', () => {
      menu.remove();
      document.body.classList.remove('engine-main-menu-visible');
    }, { once: true });
    window.addEventListener('kr-engine-sequence-ready', ({ detail: request }) => {
      const frame = document.createElement('div');
      frame.id = 'engine-sequence-frame';
      frame.setAttribute('aria-hidden', 'true');
      for (const rect of sequenceBars) {
        const bar = document.createElement('div');
        place(bar, rect, screen);
        frame.append(bar);
      }
      document.body.append(frame);
      requestAnimationFrame(() => requestAnimationFrame(() => Module._kr_post_intro_interface_event(request)));
    }, { once: true });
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
