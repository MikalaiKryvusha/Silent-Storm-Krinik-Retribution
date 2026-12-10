// Mount the lower interface from the local game template once the actor is available.
const panel = document.getElementById('native-combat-panel');
const header = document.getElementById('native-mission-top');
const diagnosticHud = document.getElementById('scene-controls');
const diagnosticState = document.getElementById('actor-state');
const stanceCommand = document.getElementById('change-stance');
const cameraTools = document.getElementById('native-hud-tools');

function positionIn(region, [, , regionWidth, regionHeight]) {
  region.style.aspectRatio = `${regionWidth} / ${regionHeight}`;
  return function place(element, [x, y, width, height]) {
    Object.assign(element.style, {
      left: `${x / regionWidth * 100}%`,
      top: `${y / regionHeight * 100}%`,
      width: `${width / regionWidth * 100}%`,
      height: `${height / regionHeight * 100}%`,
    });
    region.append(element);
    return element;
  };
}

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
  const place = positionIn(panel, layout.panel);
  const placeTop = positionIn(header, layout.header.rect);

  function showSprite(element, id, rect) {
    const texture = layout.textures[id];
    const image = images.get(String(id)).cloneNode();
    image.style.width = `${texture.width / rect[2] * 100}%`;
    element.replaceChildren(image);
    element.dataset.texture = String(texture.file);
  }

  function passiveButton(placeButton, spec, text) {
    const button = placeButton(document.createElement('button'), spec.rect);
    button.className = 'native-hud-passive';
    button.disabled = true;
    showSprite(button, spec.texture, spec.rect);
    const caption = document.createElement('span');
    caption.textContent = text;
    button.append(caption);
    return caption;
  }

  const strip = placeTop(document.createElement('div'), layout.header.frame.rect);
  strip.className = 'native-hud-frame';
  showSprite(strip, layout.header.frame.texture, layout.header.frame.rect);
  const navLabels = ['Меню', 'Выход', 'Задания', 'Журнал'];
  for (const [index, item] of layout.header.buttons.entries()) {
    passiveButton(placeTop, item, navLabels[index]);
  }

  const frame = place(document.createElement('div'), layout.frame.rect);
  frame.className = 'native-hud-frame';
  showSprite(frame, layout.frame.texture, layout.frame.rect);
  const shortcutLabels = ['Персонаж', 'Инвентарь'];
  for (const [index, shortcut] of layout.shortcuts.entries()) {
    const button = place(document.createElement('button'), shortcut.rect);
    button.className = 'native-hud-passive';
    button.disabled = true;
    button.setAttribute('aria-label', shortcutLabels[index]);
    showSprite(button, shortcut.texture, shortcut.rect);
  }
  const portraitSpec = layout.portrait;
  const [, , portraitWidth, portraitHeight] = portraitSpec.rect;
  const portrait = place(document.getElementById('native-hud-portrait'), portraitSpec.rect);
  const active = window.Module._kr_start_portrait?.(
    ...portraitSpec.anchor, portraitSpec.yaw, portraitSpec.pitch, portraitSpec.distance,
    ...layout.screen, portraitWidth, portraitHeight,
  );
  portrait.hidden = !active;

  for (const member of layout.tabs) {
    const tab = place(document.createElement('div'), member.frame.rect);
    tab.className = 'native-hud-tab';
    tab.dataset.slot = member.slot;
    showSprite(tab, member.frame.texture, member.frame.rect);
    const name = place(document.createElement('span'), member.label);
    name.className = 'native-hud-name';
    name.textContent = member.name;
    const bar = place(document.createElement('div'), member.bar.rect);
    showSprite(bar, member.bar.texture, member.bar.rect);
    const health = place(document.createElement('div'), member.life.rect);
    health.dataset.healthSlot = member.slot;
    health.setAttribute('role', 'progressbar');
    health.setAttribute('aria-label', `Здоровье: ${member.name}`);
    const value = Math.max(0, Math.min(member.health, member.maxHealth));
    health.setAttribute('aria-valuemin', '0');
    health.setAttribute('aria-valuenow', value);
    health.setAttribute('aria-valuemax', member.maxHealth);
    showSprite(health, member.life.texture, member.life.rect);
    health.firstElementChild.style.clipPath = `inset(0 ${100 * (1 - value / member.maxHealth)}% 0 0)`;
  }
  const ap = place(document.createElement('output'), layout.ap);
  ap.id = 'native-hud-ap';
  ap.setAttribute('aria-label', 'Очки действия');
  const turn = passiveButton(place, layout.turn, '');
  turn.className = 'native-hud-turn';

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
    document.body.dataset.nativeHudSize = diagnosticHud.dataset.size;
    turn.textContent = diagnosticState.dataset.mode === 'realtime' ? 'Начать бой' : 'Конец хода';
    syncCommands();
  }

  const actor = new MutationObserver(sync);
  actor.observe(diagnosticState, { attributes: true, attributeFilter: ['data-ap', 'data-mode'] });
  actor.observe(stanceCommand, { attributes: true, attributeFilter: ['disabled', 'data-target-pose'] });
  actor.observe(diagnosticHud, { attributes: true, attributeFilter: ['data-size'] });
  sync();

  cameraTools.querySelector('div').append(document.querySelector('.hud-camera'), document.getElementById('hud-large-toggle'));
  cameraTools.hidden = false;
  document.body.style.setProperty('--native-screen-ratio', layout.screen[0] / layout.screen[1]);
  document.body.style.setProperty('--native-header-ratio', layout.header.rect[3] / layout.header.rect[2]);
  document.body.classList.add('native-mission-ui');
  const cursor = new URL(layout.textures[layout.cursor.texture].src, source);
  document.getElementById('canvas').style.cursor = `url("${cursor.href}") ${layout.cursor.hotspot.join(' ')}, auto`;
  header.hidden = false;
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
