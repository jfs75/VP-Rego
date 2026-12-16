(function () {
  /* The start page redirects to /rego. Add ?esphome=1 to the address
     to stay on the ESPHome page (logs and register tools). */
  if (location.pathname === '/' && location.search.indexOf('esphome') === -1) {
    location.replace('/rego');
    return;
  }
  var FONT = 'font:15px system-ui,-apple-system,Segoe UI,Roboto,sans-serif';
  function addLink() {
    if (document.getElementById('rego-link')) return;
    var a = document.createElement('a');
    a.id = 'rego-link';
    a.href = '/rego';
    a.textContent = '← Till värmepumpens sida';
    a.style.cssText = 'display:block;margin:12px auto;max-width:900px;padding:10px 14px;' +
      'border-radius:10px;background:#0a66c2;color:#fff;text-decoration:none;' + FONT + ';text-align:center';
    document.body.insertBefore(a, document.body.firstChild);
  }
  /* The register tools (custom registers, register scanner, RAM search) from /rego/verktyg,
     at the bottom of the page. The height follows the content. */
  function addTools() {
    if (document.getElementById('rego-tools')) return;
    var box = document.createElement('div');
    box.id = 'rego-tools';
    box.style.cssText = 'margin:16px 8px 24px;' + FONT;
    var h = document.createElement('h2');
    h.textContent = 'Registerverktyg';
    h.style.cssText = 'font-size:18px;font-weight:500;margin:0 0 8px 4px';
    var f = document.createElement('iframe');
    f.src = '/rego/verktyg';
    f.title = 'Registerverktyg';
    f.style.cssText = 'display:block;width:100%;height:600px;border:0;background:transparent';
    f.setAttribute('allowtransparency', 'true');
    box.appendChild(h);
    box.appendChild(f);
    document.body.appendChild(box);
    setInterval(function () {
      try {
        var d = f.contentDocument;
        if (!d || !d.body) return;
        var hh = d.body.scrollHeight;
        if (hh > 0 && Math.abs(hh - f.offsetHeight) > 4) f.style.height = hh + 'px';
      } catch (e) { /* not loaded yet */ }
    }, 500);
  }
  function init() { addLink(); addTools(); }
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();
