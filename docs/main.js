// Points the download buttons at the files of the latest release, and keeps the links to the release page if GitHub cannot be reached.
const patterns = {
  deb: /_amd64\.deb$/,
  rpm: /\.x86_64\.rpm$/,
  appimage: /-x86_64\.AppImage$/,
  source: /^dockyard-[0-9.]+\.tar\.gz$/,
};

fetch("https://api.github.com/repos/Lusan-sapkota/dockyard/releases/latest")
  .then((response) => (response.ok ? response.json() : Promise.reject(response.status)))
  .then((release) => {
    document.querySelectorAll("[data-version]").forEach((el) => (el.textContent = release.tag_name.replace(/^v/, "")));
    for (const [kind, pattern] of Object.entries(patterns)) {
      const asset = release.assets.find((a) => pattern.test(a.name));
      if (!asset) continue;
      document.querySelectorAll(`[data-asset="${kind}"]`).forEach((el) => (el.href = asset.browser_download_url));
      document.querySelectorAll(`[data-file="${kind}"]`).forEach((el) => (el.textContent = asset.name));
    }
  })
  .catch(() => {});
