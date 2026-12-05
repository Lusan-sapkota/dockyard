#!/bin/sh
# Signs the checksums of a draft release with your key and publishes it: packaging/sign-release.sh v0.2.0
set -eu
tag=${1:?usage: sign-release.sh <tag>}
key=${DOCKYARD_SIGNING_KEY:-$HOME/.local/share/dockyard-signing/release.key}
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
gh release download "$tag" --pattern SHA256SUMS --dir "$dir"
openssl pkeyutl -sign -inkey "$key" -rawin -in "$dir/SHA256SUMS" -out "$dir/SHA256SUMS.sig"
openssl pkeyutl -verify -pubin -inkey "$(dirname "$0")/release-key.pem" -rawin -in "$dir/SHA256SUMS" -sigfile "$dir/SHA256SUMS.sig"
gh release upload "$tag" "$dir/SHA256SUMS.sig" --clobber
gh release edit "$tag" --draft=false --latest
