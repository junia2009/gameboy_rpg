// オフラインでも遊べるようにするサービスワーカー。
// 更新がすぐ反映されるよう「ネットワーク優先・失敗したらキャッシュ」。
// さらに index.html の CSS / JS には build_web.sh が ?v=<版> を付けるので、古いファイルが混ざらない。
const CACHE = 'uriboy-v12';
const FILES = ['./', 'index.html', 'style.css', 'shell.js', 'uriboy.js', 'manifest.webmanifest',
  'icons/icon-192.png', 'icons/icon-512.png', 'guide/index.html', 'guide/book.css', 'guide/book.js'];

self.addEventListener('install', (e) => {
  e.waitUntil(caches.open(CACHE).then((c) => c.addAll(FILES)).then(() => self.skipWaiting()));
});

self.addEventListener('activate', (e) => {
  e.waitUntil(caches.keys()
    .then((keys) => Promise.all(keys.filter((k) => k.startsWith('uriboy-') && k !== CACHE).map((k) => caches.delete(k))))
    .then(() => self.clients.claim()));
});

self.addEventListener('fetch', (e) => {
  if (e.request.method !== 'GET') return;
  // ブラウザの HTTP キャッシュも使わず、毎回サーバーに「新しくなった？」を確かめる
  const fresh = e.request.mode === 'navigate'
    ? fetch(e.request.url, { cache: 'no-cache' })
    : fetch(e.request, { cache: 'no-cache' });
  e.respondWith(
    fresh
      .then((res) => {
        if (res.ok) {  // エラー画面 (404 など) は のこさない
          const copy = res.clone();
          caches.open(CACHE).then((c) => c.put(e.request, copy));
        }
        return res;
      })
      .catch(() => caches.match(e.request, { ignoreSearch: true }))
  );
});
