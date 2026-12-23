# A Linux bundle with its own libraries

`tools/linux/bundle-runtime.py` packs the engine with every library it needs, except glibc
and the loader, and on request with a Vulkan driver that needs no graphics card. It is meant
for machines on which nothing can be installed. The original game's data is not in it.

```sh
LD_LIBRARY_PATH=/var/tmp/sdl3/lib python3 tools/linux/bundle-runtime.py \
    --source . --binary /var/tmp/openneoua-build-lab/engine/OpenNeoUA_Engine \
    --output /var/tmp/openneoua-build-lab/package/OpenNeoUA-linux-runtime.tar.gz --epoch 0 \
    --library-root /var/tmp/sdl3/lib \
    --software-vulkan /usr/share/vulkan/icd.d/lvp_icd.json
```

- `--library-root` allows libraries from another folder than `/lib` and `/usr/lib`. It can be
  given more than once.
- `--software-vulkan` takes the manifest of a driver and adds the driver, the Vulkan loader
  and what they need. SDL loads both while the game runs, so `ldd` does not know about them.
- `RUNTIME-INFO.json` in the archive lists every library with its package, version and hash;
  the copyright notices are in `licenses/`.

Unpack it, add the original data to `Data/` as the
[README](../README.md#quick-start-setting-up-your-game-data) says, and start
`./run-openneoua.sh`. It sets the library path and, if there is one, the bundled driver.
`VK_DRIVER_FILES` chooses another driver, `LP_NUM_THREADS` how many threads draw (2).

The other system needs the same or a newer glibc (`RUNTIME-INFO.json` says which) and an X
server.

## What it refuses

- A source folder with the original game in it, or with links that lead out of it.
- A library that is missing, that comes from outside of the allowed folders, or that is not
  for x86-64. Use it only with an engine you built yourself: `ldd` can run code of the
  program it looks at.
- Overwriting an archive.

The same input makes the same archive, byte for byte.
