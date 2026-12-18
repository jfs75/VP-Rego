(function () {
  /* The start page redirects to /rego. Add ?esphome=1 to the address
     to stay on the ESPHome page (logs and register tools). */
  if (location.pathname === '/' && location.search.indexOf('esphome') === -1) {
    location.replace('/rego');
    return;
  }
  var FONT = 'font:15px system-ui,-apple-system,Segoe UI,Roboto,sans-serif';
  /* Same language as the heat pump page: the choice made there, else the browser language. */
  var EN = (function () {
    try { var v = localStorage.getItem('regoLang'); if (v === 'sv' || v === 'en') return v === 'en'; } catch (e) { /* no storage */ }
    return !/^(sv|nb|nn|no|da)/i.test(navigator.language || '');
  })();
  function addLink() {
    if (document.getElementById('rego-link')) return;
    var a = document.createElement('a');
    a.id = 'rego-link';
    a.href = '/rego';
    a.textContent = EN ? '← To the heat pump page' : '← Till värmepumpens sida';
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
    h.textContent = EN ? 'Register tools' : 'Registerverktyg';
    h.style.cssText = 'font-size:18px;font-weight:500;margin:0 0 8px 4px';
    var f = document.createElement('iframe');
    f.src = '/rego/verktyg';
    f.title = EN ? 'Register tools' : 'Registerverktyg';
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
  /* "0" and "1" on each side of every switch, so it is clear which way is off and on.
     The ESPHome page draws its rows inside shadow roots and redraws them, so look again every second. */
  function findSwitches(root, out) {
    var all = root.querySelectorAll('*');
    for (var i = 0; i < all.length; i++) {
      var el = all[i];
      if (el.tagName === 'ESP-SWITCH') out.push(el);
      if (el.shadowRoot) findSwitches(el.shadowRoot, out);
    }
    return out;
  }
  function mark(text) {
    var s = document.createElement('span');
    s.className = 'rego-01';
    s.textContent = text;
    s.style.cssText = 'display:inline-block;width:14px;text-align:center;opacity:.6;' +
      'font:13px system-ui,-apple-system,Segoe UI,Roboto,sans-serif;vertical-align:middle;user-select:none';
    return s;
  }
  function addSwitchMarks() {
    var sw = findSwitches(document, []);
    for (var i = 0; i < sw.length; i++) {
      var el = sw[i], prev = el.previousElementSibling, next = el.nextElementSibling;
      if (!(prev && prev.className === 'rego-01')) el.parentNode.insertBefore(mark('0'), el);
      if (!(next && next.className === 'rego-01')) el.parentNode.insertBefore(mark('1'), el.nextSibling);
      if (el.style.verticalAlign !== 'middle') el.style.verticalAlign = 'middle';
    }
  }
  function init() { addLink(); addTools(); addSwitchMarks(); setInterval(addSwitchMarks, 1000); }
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();
