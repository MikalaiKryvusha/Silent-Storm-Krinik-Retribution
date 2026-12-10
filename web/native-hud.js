// Mount the lower interface from the local game template once the actor is available.
const panel = document.getElementById('native-combat-panel');
const diagnosticHud = document.getElementById('scene-controls');
const diagnosticState = document.getElementById('actor-state');
const stanceCommand = document.getElementById('change-stance');
const cameraTools = document.getElementById('native-hud-tools');

async function mountNativeHud() {
  const source = new URL('native-ui/layout.json', document.baseURI);
  const response = await fetch(source);
  if (!response.ok) return;
  const layout = await response.json();
  const images = new Map(await Promise.all(
    Object.entries(layout.textures).map(async ([id, texture]) => {
      const image = new Image();
      image.alt = '';
      image.src = new URL(texture.src, source);
      await image.decode();
      return [id, image];
    }),
  ));
  const [, , panelWidth, panelHeight] = layout.panel;
  panel.style.aspectRatio = `${panelWidth} / ${panelHeight}`;
  panel.style.setProperty('--native-screen-ratio', layout.screen[0] / layout.screen[1]);

  function place(element, [x, y, width, height]) {
    Object.assign(element.style, {
      left: `${x / panelWidth * 100}%`,
      top: `${y / panelHeight * 100}%`,
      width: `${width / panelWidth * 100}%`,
      height: `${height / panelHeight * 100}%`,
    });
    panel.append(element);
    return element;
  }

  function showSprite(element, id, rect) {
    const texture = layout.textures[id];
    const image = images.get(String(id)).cloneNode();
    image.style.width = `${texture.width / rect[2] * 100}%`;
    element.replaceChildren(image);
    element.dataset.texture = String(texture.file);
  }

  const frame = place(document.createElement('div'), layout.frame.rect);
  frame.className = 'native-hud-frame';
  showSprite(frame, layout.frame.texture, layout.frame.rect);

  const name = place(document.createElement('span'), layout.tab);
  name.className = 'native-hud-name';
  name.textContent = document.getElementById('hud-actor-name').textContent;
  const ap = place(document.createElement('output'), layout.ap);
  ap.id = 'native-hud-ap';
  ap.setAttribute('aria-label', 'Очки действия');

  let poseMenu = false;
  const commands = layout.slots.map(rect => {
    const button = place(document.createElement('button'), rect);
    button.type = 'button';
    button.className = 'native-hud-command';
    return button;
  });
  const mainLabels = ['Атака', 'Движение', 'Поворот', 'Отмена', 'Режим оружия', 'Стойка', 'Движение боком', 'Скрытность'];
  const poseLabels = ['Бежать', 'Встать', 'Присесть', 'Лечь', '', '', '', 'Назад'];

  function syncCommands() {
    const crouched = stanceCommand.dataset.targetPose === 'stand';
    const pose = layout.pose;
    const textures = poseMenu
      ? [pose.runDisabled, pose.stand, pose.crouch, pose.crawlDisabled, null, null, null, pose.back]
      : layout.disabledMain.map((texture, slot) => slot === 5 ? (crouched ? pose.crouch : pose.stand) : texture);
    for (const [slot, button] of commands.entries()) {
      const texture = textures[slot];
      button.hidden = texture === null;
      if (button.hidden) continue;
      const label = (poseMenu ? poseLabels : mainLabels)[slot];
      button.setAttribute('aria-label', label);
      button.title = label;
      button.removeAttribute('aria-pressed');
      if (poseMenu) {
        const change = slot === 1 || slot === 2;
        const selected = change && (slot === 1 ? !crouched : crouched);
        button.disabled = slot !== 7 && (!change || (!selected && stanceCommand.disabled));
        if (change) button.setAttribute('aria-pressed', String(selected));
      } else {
        button.disabled = slot !== 5;
      }
      showSprite(button, texture, layout.slots[slot]);
    }
  }

  for (const [slot, button] of commands.entries()) {
    button.addEventListener('click', () => {
      if (!poseMenu) {
        poseMenu = true;
      } else {
        const target = slot === 1 ? 'stand' : slot === 2 ? 'crouch' : '';
        if (target === stanceCommand.dataset.targetPose) stanceCommand.click();
        poseMenu = false;
      }
      syncCommands();
      commands[poseMenu ? (stanceCommand.dataset.targetPose === 'stand' ? 2 : 1) : 5].focus();
    });
  }

  function sync() {
    ap.value = diagnosticState.dataset.ap;
    panel.dataset.size = diagnosticHud.dataset.size;
    syncCommands();
  }

  const actor = new MutationObserver(sync);
  actor.observe(diagnosticState, { attributes: true, attributeFilter: ['data-ap'] });
  actor.observe(stanceCommand, { attributes: true, attributeFilter: ['disabled', 'data-target-pose'] });
  actor.observe(diagnosticHud, { attributes: true, attributeFilter: ['data-size'] });
  sync();

  cameraTools.querySelector('div').append(document.querySelector('.hud-camera'), document.getElementById('hud-large-toggle'));
  cameraTools.hidden = false;
  panel.hidden = false;
  diagnosticHud.classList.add('native-panel-active');
}

function showWhenActorIsReady() {
  if (diagnosticHud.hidden) return;
  visibility.disconnect();
  diagnosticHud.classList.add('native-panel-loading');
  mountNativeHud()
    .catch(error => console.warn('[KR] Could not load the original combat panel:', error))
    .finally(() => diagnosticHud.classList.remove('native-panel-loading'));
}

const visibility = new MutationObserver(showWhenActorIsReady);
visibility.observe(diagnosticHud, { attributes: true, attributeFilter: ['hidden'] });
showWhenActorIsReady();
