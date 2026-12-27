#!/bin/sh
set -eu
export PYTHONDONTWRITEBYTECODE=1
cd /tmp
PYTHONPATH=/fruit/sdk/layout python3 /project/tools/vehicles.py /game/data_concat.rpf /tmp/inputs
cp /project/profiles/*.h /tmp/inputs/
(cd /tmp/inputs && sha256sum -c /project/tools/inputs.sha256)
mkdir -p local/FruitBasket garage-auto112/build
cp -R /fruit/sdk local/FruitBasket/
sdk=local/FruitBasket/sdk
cp /project/sdk/runtime/* "$sdk/runtime/"
cp -R /project/src/app probe149
cp -R /project/src/photo probe148
cp -R /project/src/garage-* .
cp /project/assets/ui/*.png probe149/
cp /tmp/inputs/textures.txt /tmp/inputs/items.inc /tmp/inputs/verified.h garage-auto112/build/
mkdir -p probe149/build
cp /tmp/inputs/photo_profile.h probe149/build/
mkdir -p /tmp/generated
python3 /project/tools/photo_headers.py
cp probe149/build/photo_key.h probe149/build/gallery_lookup.h /tmp/generated/
PYTHONPATH="$sdk/layout:probe149" python3 /project/tools/ui_edits.py /tmp/generated
(cd /tmp/generated && sha256sum -c /project/tools/generated.sha256)
cp /tmp/generated/layouts147.h /tmp/generated/cover349.inc /tmp/generated/alpha350.inc "$sdk/runtime/"
cp /tmp/inputs/specs368.h /tmp/inputs/models.inc probe149/
cp probe149/*.c probe149/*.h probe149/*.inc probe148/
cp /project/tools/*.c probe149/
cp probe148/replace.h probe149/
python3 - <<'PY'
from pathlib import Path
p=Path("probe148/app.c")
needle='\n#include "models.inc"\n'
assert p.read_text().count(needle)==1
p.write_text(p.read_text().replace(needle,Path("/tmp/inputs/models.inc").read_text()))
PY
cp /project/assets/ui/gauges369.h probe148/
cc -std=gnu11 -O2 -I"$sdk/runtime" garage-foto93/test_original.c -o test-original
./test-original
cc -std=gnu11 -O2 -I"$sdk/runtime" -I/project/src/app probe149/test_hd_pair.c -o test-hd
./test-hd
make -C probe149 test test-errors all
(cd "$(mktemp -d)" && MG_DUPLICATES=1 /tmp/probe149/build/desktop-test)
(cd probe149/build && mkdir -p photos && MG200_CARD=1 ./desktop-test)
client=probe149/build/garagename.elf
python3 /project/tools/metadata.py "$client" "$sdk/runtime/standalone353.h"
python3 "$sdk/tools/embed.py" "$sdk/runtime/client354.h" MG_CLIENT="$client"
sed -i '/^PHONED_GEN :=/s@$(B)/store.h@@' "$sdk/Makefile"
python3 - <<'PY'
from pathlib import Path
p=Path("local/FruitBasket/sdk/layout/phonekit/framework.py")
key="prog = p.bytes()"
assert p.read_text().count(key)==1
source=p.read_text().replace(key,"prog = open('/tmp/generated/launcher163.bin','rb').read() if name=='phone_launcher' else p.bytes()")
# This runtime hosts only Sunshine. Keep the existing focus visibility gate,
# but avoid a blank caption until the shared PhoneAppUI text slot updates.
dynamic="tx.insert_before('Style', bind_text(ui.NAME())); tx.insert_before('Style', ui.S('RawText', ui.STR(' ')))"
assert source.count(dynamic)==1
p.write_text(source.replace(dynamic,"tx.insert_before('Style', ui.S('RawText', ui.STR('Sunshine Garage')))"))
PY
python3 /project/tools/abi388.py "$sdk/runtime/nt.asm" /tmp
make -C "$sdk" build/phoned.elf
python3 - <<'PY'
from pathlib import Path
host=Path("local/FruitBasket/sdk/build/phoned.elf").read_bytes()
client=Path("probe149/build/garagename.elf").read_bytes()
assert host.count(client)==1
import struct
assert b"PhotoB4 preview timeout" in client and b" - PhotoB" not in host and b"PhotoA3" not in host
for key in (0x4565e7460cd71e92,0xdbf19eaef93e96f9):
    assert struct.pack("<QHHB3xI",key,256,256,0x62,65536) in client
assert b"SunshineGarage v1.0.0 is ready\0" in host
assert b"SunshineGarage v1.0.0 - Waiting for GTA VI\0" in host
assert b"SunshineHost.elf\0" in host and b"SunshineGarage.elf\0" in client
PY
cp "$sdk/build/phoned.elf" /out/SunshineGarage.elf
sha256sum "$client" /out/SunshineGarage.elf
