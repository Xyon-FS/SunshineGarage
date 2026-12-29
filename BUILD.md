# Build SunshineGarage

For a release build, check out its matching tag. Run the commands below from the repository root in a POSIX shell with Docker configured for Linux containers. Creating the toolchain image requires internet access.

Use an authorized local copy of `data_concat.rpf` from **PPSA38500, build 01.002.001**. The same build input is required for the experimental `01.003.001` profile. The build produces a single ELF for both game versions. The archive is not included. Replace the example path with its absolute path on your machine.

```sh
set -eu
DATA="/absolute/path/to/data_concat.rpf"
test -f "$DATA"
docker build -t sunshine-build:1 -f tools/Dockerfile tools
mkdir -p build
docker run --rm --network none --read-only --tmpfs /tmp:exec \
  -v "$PWD:/project:ro" -v "$PWD/upstream/FruitBasket:/fruit:ro" \
  -v "$DATA:/game/data_concat.rpf:ro" -v "$PWD/build:/out:rw" \
  sunshine-build:1 sh /project/tools/build.sh
```

The build runs automated integrity checks and tests, then generates `build/SunshineGarage.elf` and `build/SHA256SUMS.txt`. A build timestamp can change the final checksum. Use the release checksum only for the downloaded ELF.

## Editing the interface

The build uses the artwork in `assets/ui`. To regenerate it, use the functions in [art364.py](tools/art364.py) and [art369.py](tools/art369.py) with Pillow, NumPy and `upstream/FruitBasket/sdk/layout` on `PYTHONPATH`. Set `SUNSHINE_FONT` to a licensed Arial Black font file for the wordmark.
