// Production service worker: stores a local copy of previously fetched website assets.
// It does not store passenger data; see frontend/airline_api.js for reservations.
// Change the cache version when you want old cached assets to be discarded.
const CACHE = "aeroline-v2-cpp";
// Install: pre-cache the entry page, compiled backend, image and app metadata.
self.addEventListener("install", (e) =>
  e.waitUntil(
    caches
      .open(CACHE)
      .then((c) =>
        c.addAll([
          "/",
          "/airline.wasm",
          "/assets/coast.webp",
          "/assets/icon.png",
          "/manifest.webmanifest",
        ]),
      ),
  ),
);
// Activate: discard outdated cache names so old builds do not accumulate.
self.addEventListener("activate", (e) =>
  e.waitUntil(
    caches
      .keys()
      .then((keys) =>
        Promise.all(
          keys.filter((k) => k !== CACHE).map((k) => caches.delete(k)),
        ),
      ),
  ),
);
// Fetch: handle only same-origin GET requests; prefer the network, fall back to cache.
self.addEventListener("fetch", (e) => {
  if (
    e.request.method !== "GET" ||
    new URL(e.request.url).origin !== location.origin
  )
    return;
  e.respondWith(
    fetch(e.request)
      .then((r) => {
        if (r.ok) {
          // A response body can only be consumed once; cache a clone.
          const clone = r.clone();
          caches.open(CACHE).then((c) => c.put(e.request, clone));
        }
        return r;
      })
      .catch(() =>
        caches
          .match(e.request)
          .then(
            (r) =>
              r ||
              (e.request.mode === "navigate"
                ? caches.match("/")
                : Response.error()),
          ),
      ),
  );
});
