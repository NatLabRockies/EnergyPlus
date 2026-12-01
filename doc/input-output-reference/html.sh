#!/usr/bin/env bash
# Convenience wrapper for manually building the chunked HTML doc without going through CMake.
# The actual build (used by `cmake --build . --target zHTML_input-output-reference` when
# BUILD_HTML_DOCS=ON) lives in ../cmake/BuildHtmlDocumentation.cmake.
set -euo pipefail
cd "$(dirname "$0")"

ASSETS=../html

rm -Rf chunked/

pandoc --to=chunkedhtml \
  --mathml \
  --standalone=true \
  --table-of-contents=true \
  --split-level=2 \
  --chunk-template=%i.html \
  --output=chunked \
  --variable=home-url:../index.html \
  --template "$ASSETS/template_chunked.html" \
  --css=style.css \
  --number-sections=false \
  --include-in-header "$ASSETS/header.html" \
  --include-after-body "$ASSETS/footer.html" \
  --lua-filter="$ASSETS/bootstrap-tables.lua" \
  --lua-filter="$ASSETS/numbered-cross-references.lua" \
  --lua-filter="$ASSETS/object-index.lua" \
  --lua-filter="$ASSETS/title-page.lua" \
  input-output-reference.tex

python3 "../cmake/fix_chunked_html.py" chunked --guide input-output-reference

# Build the search index from page, group, object, and field headings in the sitemap.
python3 "../cmake/build_search_index.py" chunked/sitemap.json chunked/search-index.js

# Copy assets that pandoc doesn't copy for chunked output
cp "$ASSETS/style.css" chunked/
mkdir -p chunked/media
cp ../../release/ep_nobg.svg chunked/media/
