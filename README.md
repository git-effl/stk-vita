<p align="center">
 <img src="https://github.com/git-effl/stk-vita/blob/master/data/gui/icons/logo.png">
</p>

<p align="center">A PSVita port of SuperTuxKart,version 0.9.3.</p>

## Build the VPK
> [!WARNING]
> To build,i reccomend MSYS2 or Arch Linux. But any Distro should work.
### First you need to install:
- [VitaSDK](https://vitasdk.org) 
- These VitaSDK libraries:
  ```bash
  vdpm install sdl2 libpng libjpeg-turbo freetype harfbuzz libogg libvorbis openal-soft curl zlib zstd bullet enet
  ```
- [stk-assets](https://sourceforge.net/p/supertuxkart/code/HEAD/tree/stk-assets-release/0.9.3/) 

### Then run this:
```bash
cmake -S vita -B build-vita  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 
cmake --build build-vita -j$(nproc)
```
### And you are done!

## Credits & Inspiration
* **Original Idea:** This [SuperTuxKart port made for PSVita](https://www.reddit.com/r/vitahacks/comments/1wkf9m5/supertuxkart_wip_port_for_playstation_vita_with/) showcase on r/vitahacks and this [experimental PSVita port](https://github.com/edgarlugo/stk-code) inspired me to make this port.
* **Original Game:** [SuperTuxKart](https://supertuxkart.net) by the SuperTuxKart Development Team.
* **Irrlicht:** Original Engine for SuperTuxKart,modified to render graphics using the PSVita CPU, [Licensed under zlib license](https://github.com/git-effl/stk-vita/blob/78bd7a60a8bb64eb4ce9a68c2c0af08d3315ce93/lib/irrlicht/readme.txt#L137)
* **SDL2:** Uses code from SDL2, [Licensed under zlib license](https://github.com/git-effl/stk-vita/blob/main/SDL-LICENSE.txt)
* **VitaSDK:** Uses Vita Headers, [Licensed under MIT License](https://github.com/git-effl/stk-vita/blob/main/VITA-LICENSE.txt) and [newlib](https://github.com/vitasdk/newlib),originally made by Red Hat and newlib contributors,forked to PSVita by VitaSDK, licensed under MIT/BSD.

## License
- Licensed under GPL v.3.0
- Livearea Assets are taken from Jean-Manuel Clémençon (0.9.1 poster), rastapax (logos) and The SuperTuxKart Team, licensed under CC-BY-SA 3.0 or GPL 3.0
- Check out more at [the COPYING file](https://github.com/git-effl/stk-vita/blob/main/COPYING)
