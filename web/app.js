const trace = document.querySelector('#trace');
const scrub = document.querySelector('#scrub');
const toggle = document.querySelector('#toggle');
let result;
let timer;

function render(tick) {
  const current = Math.min(tick, result.decisions.length - 1);
  const phase = result.decisions[current];
  document.querySelector('#phase').textContent = phase < 0 ? 'Clearance' : `Phase ${phase}`;
  document.querySelector('#scenario').textContent = `${result.scenario} / ${result.seed}`;
  document.querySelector('#queues').textContent = Object.values(result.final_queues).join(' · ');
  document.querySelector('#clock').textContent = `${tick} / ${result.ticks}`;
  for (const id of [0, 1, 2, 3]) {
    const active = phase >= 0 && (phase === 0 ? id === 0 || id === 2 : id === 1 || id === 3);
    document.querySelector(`#lamp${id}`).className = `lamp p${id}${active ? ' green' : phase < 0 ? ' clear' : ''}`;
  }
  [...trace.children].forEach((cell, index) => cell.classList.toggle('current', index === current));
}

fetch('data/demo.json')
  .then(response => {
    if (!response.ok) throw new Error('Demo data could not be loaded');
    return response.json();
  })
  .then(data => {
    result = data;
    scrub.max = String(data.decisions.length - 1);
    for (const phase of data.decisions) {
      const cell = document.createElement('i');
      cell.className = `tick ${phase < 0 ? 'clear' : `p${phase}`}`;
      trace.append(cell);
    }
    render(0);
    scrub.addEventListener('input', () => render(Number(scrub.value)));
    toggle.addEventListener('click', () => {
      if (timer) {
        clearInterval(timer);
        timer = undefined;
        toggle.textContent = 'Play';
        return;
      }
      if (Number(scrub.value) >= Number(scrub.max)) scrub.value = '0';
      toggle.textContent = 'Pause';
      timer = setInterval(() => {
        const next = Number(scrub.value) + 1;
        scrub.value = String(next);
        render(next);
        if (next >= Number(scrub.max)) {
          clearInterval(timer);
          timer = undefined;
          toggle.textContent = 'Play';
        }
      }, 160);
    });
  })
  .catch(error => { document.querySelector('#phase').textContent = error.message; });
