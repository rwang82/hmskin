#!/bin/bash
# renders the SVGs next to this script into demo_wcmp/assets/wcmp/image ( the sizes the pages use at 1x );
# a flat picture keeps its edges as PNG. run from anywhere; Chrome must be installed.
CHROME="/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$ROOT/demo_wcmp/assets/wcmp/image"
mkdir -p "$OUT"
render() {   # name width height
	"$CHROME" --headless=new --disable-gpu --hide-scrollbars --default-background-color=00000000 \
		--window-size="$2,$3" --screenshot="$OUT/$1.png" "file://$ROOT/tools/art/$1.svg" >/dev/null 2>&1 && echo "ok $1.png ($2x$3)"
}
render parking_1 400 300
render parking_2 400 300
render parking_3 400 300
render avatar 240 240
