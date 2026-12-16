// PROTOTYPE, throwaway: lets prototype_web_layout.html show each page prototype's
// settled web section inside an <iframe>. With ?embed=1 it hides the prototype's own
// switcher, fake tabs and simulation knobs, and reports its height to the parent.
// ?sc=norx picks the "No GNSS Receiver" scenario where the prototype has one.
"use strict";
(() => {
  const q = new URLSearchParams(location.search);
  if (!q.get('embed')) return;
  const css = document.createElement('style');
  css.textContent = `#switcher,.tabs,.opts,.knobs,details,.note,#state{display:none!important}
    main{margin:0!important}.panel{border:0!important;padding:0!important}
    body{padding:0!important;margin:0!important;background:transparent!important}
    html{overflow:hidden}`;
  document.head.append(css);
  const sc = q.get('sc');
  if (sc) {
    const sel = document.getElementById('sc');
    if (sel && [...sel.options].some(o => o.value === sc)) {
      sel.value = sc; sel.dispatchEvent(new Event('change'));
    }
  }
  let last = 0;
  const report = () => {
    const h = document.getElementById('root').getBoundingClientRect().height;
    if (Math.abs(h - last) > 1) { last = h; parent.postMessage({embed: q.get('embed'), h}, '*'); }
  };
  new ResizeObserver(report).observe(document.getElementById('root'));
  setInterval(report, 500);
})();
