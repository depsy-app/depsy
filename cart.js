const {wa, sym, slug} = document.body.dataset, $ = id => document.getElementById(id);
const all = q => [...document.querySelectorAll(q)];
const key = 'cart:' + slug, cards = all('.product-card'), grid = document.querySelector('.product-grid');
const money = c => sym + (c / 100).toFixed(2).replace('.', ',');
const plain = s => s.normalize('NFD').replace(/\p{M}/gu, '').toLowerCase();
let cart = {};
try { cart = JSON.parse(localStorage.getItem(key)) || {}; } catch {}

// ---- filtros ----
function filter() {
  const text = plain($('q').value), cats = all('[name=cat]'), on = cats.filter(c => c.checked).map(c => c.value);
  const max = +$('max').value, sale = $('only-sale').checked, sort = $('sort').value;
  let shown = 0;
  for (const c of cards) {
    const d = c.dataset;
    c.hidden = !(plain(d.name + ' ' + d.cat).includes(text) && (!d.cat || on.includes(d.cat))
      && +d.price <= max && (!sale || d.sale === '1') && (on.length === cats.length || d.cat));
    if (!c.hidden) shown++;
  }
  const cmp = {asc: (a, b) => a.dataset.price - b.dataset.price, desc: (a, b) => b.dataset.price - a.dataset.price,
    name: (a, b) => a.dataset.name.localeCompare(b.dataset.name)}[sort];
  grid.append(...(cmp ? [...cards].sort(cmp) : cards));
  $('max-label').textContent = money(max);
  $('status').textContent = `Mostrando ${shown} de ${cards.length}`;
  const current = sale ? 'sale' : on.length === cats.length ? '' : on.length === 1 ? on[0] : null;
  all('.nav-link').forEach(a => a.dataset.nav === current ? a.setAttribute('aria-current', 'page') : a.removeAttribute('aria-current'));
}
all('[data-nav]').forEach(a => a.onclick = () => {
  const k = a.dataset.nav;
  all('[name=cat]').forEach(c => c.checked = k === '' || k === 'sale' || c.value === k);
  $('only-sale').checked = k === 'sale';
  filter();
});
$('filters').oninput = $('q').oninput = filter;
$('filters').onreset = () => { $('q').value = ''; setTimeout(filter); };
$('search').onsubmit = e => { e.preventDefault(); filter(); };
if ($('dismiss')) $('dismiss').onclick = () => $('banner').hidden = true;

// ---- carrito ----
function draw() {
  let total = 0, count = 0; const lines = [];
  $('cart').replaceChildren();
  for (const c of cards) {
    const id = c.dataset.id, n = cart[id]; if (!n) continue;
    const sub = n * c.dataset.price; total += sub; count += n;
    const text = `${n} x ${c.dataset.name} — ${money(sub)}`; lines.push(text);
    const li = document.createElement('li'), b = document.createElement('button');
    b.textContent = '−'; b.setAttribute('aria-label', 'Quitar uno');
    b.onclick = () => { if (!--cart[id]) delete cart[id]; draw(); };
    li.append(text + ' ', b); $('cart').append(li);
  }
  $('count').textContent = count;
  $('total').textContent = 'Total: ' + money(total);
  if (count) $('send').href = `https://wa.me/${wa}?text=` + encodeURIComponent(['Pedido:', ...lines, 'Total: ' + money(total)].join('\n'));
  else $('send').removeAttribute('href');
  try { localStorage.setItem(key, JSON.stringify(cart)); } catch {}
}
cards.forEach(c => c.querySelector('.btn-buy').onclick = () => { cart[c.dataset.id] = (cart[c.dataset.id] || 0) + 1; draw(); });
$('open-cart').onclick = () => $('cart-dialog').showModal();
$('close').onclick = () => $('cart-dialog').close();
$('clear').onclick = () => { cart = {}; draw(); };
draw();
filter();
