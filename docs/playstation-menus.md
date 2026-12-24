# PlayStation menus

The cancelled PlayStation version of *Urban Assault* had menu pictures of its own, eight in
all. When they are installed, the pages of this game's menu show them.

![The title page with the picture of the PlayStation version](images/playstation-menus.jpg)

The pictures belong to the game and are not in this repository. A tool takes them from one or
two of the prototype discs ([which there are](https://github.com/CodaLilitari/OpenUrbanAssaultPSX/blob/main/docs/builds.md)).

## Installing them

Get [OpenUrbanAssaultPSX](https://github.com/CodaLilitari/OpenUrbanAssaultPSX) and run this in
its folder. It needs Python 3.10 or newer and nothing else.

```
python3 tools/ua_assets.py menus GAME DISC [DISC]
```

`GAME` is the folder of the game, the one with `Data` in it. `DISC` is the `.cue` file of a
prototype. Four of the pictures are on the discs from December 1998 to March 1999, the other
four on those from May and June. With discs of one kind only, some pages share a picture.

## Switching them off

*PlayStation Menus* in the Options, or `ui.playstation_menus = no` in `Data/OpenNeoUA.ini`.
The option is there only when `PlayStation/title.png` is.

## Good to know

- The files are ordinary pictures in `Data/Levels/Bg/PlayStation`: `title`, `multiplayer`,
  `arena`, `database`, `input`, `options`, `save` and `about`. You can replace them with others.
  A page without a file there has the PC game's picture.
- The tool darkens all but the title, because text stands right on them.
- The map of the campaign and the workshop keep their pictures.
