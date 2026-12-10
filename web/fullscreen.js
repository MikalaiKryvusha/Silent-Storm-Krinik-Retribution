const button = document.getElementById('fullscreen-toggle');
const root = document.documentElement;
const active = () => (document.fullscreenElement || document.webkitFullscreenElement) === root;
const supported = Boolean((root.requestFullscreen && document.fullscreenEnabled) ||
                          (root.webkitRequestFullscreen && document.webkitFullscreenEnabled));
function sync() {
  const on = active();
  button.textContent = on ? 'Выйти из полного экрана' : 'Полный экран';
  button.setAttribute('aria-pressed', String(on));
}
sync();
button.disabled = !supported;
if (!supported) button.title = 'Браузер не предоставляет полноэкранный режим';
button.addEventListener('click', async () => {
  try {
    if (active()) await (document.exitFullscreen || document.webkitExitFullscreen).call(document);
    else await (root.requestFullscreen || root.webkitRequestFullscreen).call(root);
    button.removeAttribute('title');
  } catch (error) {
    button.title = error.message;
  }
  sync();
});
document.addEventListener('fullscreenchange', sync);
document.addEventListener('webkitfullscreenchange', sync);
