const {wa, sym, slug} = document.body.dataset, $ = id => document.getElementById(id);
const key = 'cart:' + slug;
let cart = {};
try { cart = JSON.parse(localStorage.getItem(key)) || {}; } catch {}
const cards = [...document.querySelectorAll('.product-card')];
const money = c => sym + (c / 100).toFixed(2).replace('.', ',');
function draw() {
  let total = 0; const lines = [];
  $('cart').replaceChildren();
  for (const c of cards) {
    const n = cart[c.dataset.id]; if (!n) continue;
    const sub = n * c.dataset.price; total += sub;
    const text = `${n} x ${c.dataset.name} — ${money(sub)}`; lines.push(text);
    const li = document.createElement('li'), b = document.createElement('button');
    b.textContent = '−'; b.setAttribute('aria-label', 'Quitar uno');
    b.onclick = () => { if (!--cart[c.dataset.id]) delete cart[c.dataset.id]; draw(); };
    li.append(text + ' ', b); $('cart').append(li);
  }
  $('total').textContent = 'Total: ' + money(total);
  if (lines.length) $('send').href = `https://wa.me/${wa}?text=` + encodeURIComponent(['Pedido:', ...lines, 'Total: ' + money(total)].join('\n'));
  else $('send').removeAttribute('href');
  try { localStorage.setItem(key, JSON.stringify(cart)); } catch {}
}
cards.forEach(c => c.querySelector('.btn-buy').onclick = () => { cart[c.dataset.id] = (cart[c.dataset.id] || 0) + 1; draw(); });
$('q').oninput = e => cards.forEach(c => c.hidden = !c.dataset.name.toLowerCase().includes(e.target.value.toLowerCase()));
$('clear').onclick = () => { cart = {}; draw(); };
draw();
