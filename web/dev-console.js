// The panel, Playwright and the external CLI all call the same registered WASM method.
if (new URLSearchParams(location.search).has('dev')) {
  const call = (line = 'help') => {
    if (typeof line !== 'string' || /[\0\r\n]/.test(line) || line.length > 2048) return { ok:false, error:'Expected one command line (up to 2048 characters)' };
    if (document.documentElement.dataset.devRuntime !== 'ready' || !window.Module?._kr_dev_command)
      return { ok:false, error:'Developer methods are not ready in this build' };
    return JSON.parse(Module.ccall('kr_dev_command', 'string', ['string'], [line]));
  };
  window.sskrDev = Object.freeze({ call });
  const toggle = document.createElement('button');
  toggle.id = 'dev-toggle';
  toggle.textContent = 'Пульт · F2';
  const panel = document.createElement('section');
  panel.id = 'dev-console';
  panel.hidden = true;
  panel.setAttribute('aria-label','Пульт разработчика');
  panel.innerHTML = '<header><strong>Пульт разработчика</strong><button type="button" aria-label="Закрыть">×</button></header>'+
    '<nav aria-label="Инспекция"></nav><form><input aria-label="Команда движка" list="dev-command-names" autocomplete="off" placeholder="help"><datalist id="dev-command-names"></datalist><button>Вызвать</button></form>'+
    '<pre aria-live="polite"></pre>';
  document.querySelector('.viewport-bar').append(toggle);
  document.body.append(panel);
  const form = panel.querySelector('form'), input = panel.querySelector('input'), output = panel.querySelector('pre');
  const history = [];
  let index = 0;
  function run(line) {
    const result = call(line);
    output.textContent = '> ' + line + '\n' + JSON.stringify(result.ok ? result.value : result.error, null, 2);
    if (history.at(-1) !== line) history.push(line);
    index = history.length;
  }
  function show(open) {
    panel.hidden = !open; toggle.setAttribute('aria-expanded', String(open));
    if (!open) { document.querySelector('#canvas')?.focus(); return; }
    const result = call('help');
    if (result.ok) panel.querySelector('datalist').replaceChildren(...result.value.map(cmd => new Option(cmd.description, cmd.name)));
    input.focus();
  }
  toggle.setAttribute('aria-controls',panel.id);
  toggle.setAttribute('aria-expanded','false');
  toggle.onclick = () => show(panel.hidden);
  panel.querySelector('header button').onclick = () => show(false);
  form.onsubmit = event => { event.preventDefault();run(input.value.trim() || 'help');input.select(); };
  for (const [label, command] of [['Сцена','scene.state'],['Точки','scene.targets'],['К центру','camera.frame center'],['Камеры','camera.presets']]) {
    const b = document.createElement('button'); b.type='button'; b.textContent=label;
    b.onclick=()=>{input.value=command;run(command);}; panel.querySelector('nav').append(b);
  }
  window.addEventListener('keydown', event => {
    if (event.code === 'F2') { event.preventDefault(); if (!event.repeat) show(panel.hidden); }
    else if (!panel.hidden && event.key === 'Escape') {event.preventDefault();show(false);}
  });
  input.addEventListener('keydown', event => {
    if (event.code !== 'F2' && event.key !== 'Escape') event.stopPropagation();
    if (event.key !== 'ArrowUp' && event.key !== 'ArrowDown') return;
    event.preventDefault();
    index = Math.max(0, Math.min(history.length, index + (event.key === 'ArrowUp' ? -1 : 1)));
    input.value = history[index] || '';
  });
}
