# Music GO: a YouTube music player for PSP

**Developed by Dea Avega Editya with the Claude Opus 5.6 model.**

https://github.com/deavega/music-go

![Music GO on a PSP Go](docs/mockup.jpg)

For the PSP Go and other PSPs with custom firmware. One `EBOOT.PBP` that talks directly to YouTube Music, with no computer in between and no account. Inspired by [Aeri](https://github.com/grapedjuice/aeri).

- **Home and Popular**: new releases, charts, top artists, moods and genres for the country you choose.
- **Search** songs, videos, albums, playlists, and artists.
- **Automatic mix**: play one song and similar songs are lined up after it.
- **Video**: watch the video that goes with a song, full screen, in sync with the sound. 144p by default, 240p in Settings.
- **Downloads**: keep songs, albums, or playlists on the PSP and play them without WiFi.
- **Scrolling lyrics** that follow the song.
- **Favorites and playlists** stored on the PSP. YouTube albums and playlists can be saved too.
- **Equalizer** with five bands and nine presets, a sound booster up to +9 dB with a peak limiter, and volume levelling between songs.
- Continues after the PSP has been asleep.
- The next song is prepared in advance. Songs you have played come from the cache.
- **English or Indonesian** interface: Settings (SELECT) → Language.
- Six themes: Lavender, Sky, Mint, Peach, Lemon, Dark. The player follows the cover's color.

## Important: enable the wpa2psp plugin

The PSP does not support WPA2 out of the box, so it cannot join most home WiFi networks or phone hotspots. Without this step Music GO opens, but nothing loads.

1. Download `wpa2psp.prx` from [github.com/Kethen/wpa2psp](https://github.com/Kethen/wpa2psp/releases) and copy it to the `seplugins` folder.
2. Add this line to **both `game.txt` and `vsh.txt`** (in the `seplugins` folder; create the files if they do not exist):
   - PSP Go, internal storage: `ef0:/seplugins/wpa2psp.prx 1`
   - Other PSPs, Memory Stick: `ms0:/seplugins/wpa2psp.prx 1`
3. Restart the PSP. In Recovery Menu → Plugins, check that `wpa2psp` is enabled.
4. In Settings → Network Settings, create a connection to your WiFi (2.4 GHz), then run Test Connection.

`vsh.txt` is used by the PSP menu to create the connection, `game.txt` by Music GO. With only one of them filled in, the connection test can pass while music still does not load. Recent versions of the ARK-4 CFW do not need this plugin, because WPA2 support is built in.

## Install

Copy the `MusicGO` folder to `PSP/GAME/` on the PSP, then open it from the Game menu. To update, replace the files in the old folder; favorites and playlists are kept.

New installs start with the United States charts. Change this in Settings (SELECT) → Country.

**If the PSP turns off or freezes when the app opens,** disable the CWCheat plugin for games and restart the PSP.

## Controls

| Screen | Buttons |
|---|---|
| Anywhere | ♪ or □ pause/play, START opens the player, O back |
| Tabs | L/R change tab, SELECT settings |
| Shelves and lists | X open or play, △ options |
| Search | △ type, ◀ ▶ type of result |
| Player | X pause, L/R change song, ◀ ▶ skip 10 seconds, ▲ lyrics, ▼ queue, □ favorite, SELECT shuffle, △ options |
| Video | X pause, ◀ ▶ skip 10 seconds, L/R change song, □ favorite, O close |
| Queue | X play, □ remove |
| Equalizer | L/R preset, ◀ ▶ choose band, ▲ ▼ adjust, □ flat |

## Video

If video misbehaves, open an issue and attach `data/video.txt`.

On the player, press △ → Watch video. Choosing a result under Search → Videos opens the video directly. Many songs have only a still picture as their video.

The sound always comes first: when the PSP cannot keep up, pictures are dropped and the music plays on. `data/video.txt` lists the speed of the last video.

## Downloads

Press △ on a song → Download, or choose the arrow button next to Play on an album or playlist to download all of its songs. Downloads continue in the background while WiFi is on.

Find them under Library → Downloads. They play without WiFi, covers included; lyrics, mixes, and video still need WiFi. Downloads hold up to 250 songs, about 1 MB per minute of music at 128 kbps, and are not removed by the cache limit or Clear cache. When the next song in the queue is not on the PSP and there is no WiFi, Music GO skips to one that is.

**Saving to the M2 card.** On a PSP Go with a Memory Stick Micro (M2) inserted, set Settings → Save downloads to → M2 card. New downloads then go to the `MusicGO` folder on the card. To move songs you already have, open Library → Downloads and choose Move to M2 (or Move to internal after switching the setting back); you can keep listening while they move. If you take the card out, its songs stay in the list and play again as soon as the card is back; with WiFi on, they stream from YouTube Music in the meantime.

## If songs do not play

YouTube changes its system from time to time, and an app that reads from it directly can stop working. Music GO tries several routes in turn. If all of them fail:

- `data/suara.txt` lists every step of the last attempts, and `data/gagal.txt` the last failure (both in Indonesian). Attach them when you report a problem.
- The list of routes can be replaced without a new version, with a file called `klien.txt` next to `EBOOT.PBP`. One route per line: `NAME|number|version|make|model|os|os version|user-agent`.

## Limits

- Age-restricted songs, Premium-only songs, and live streams cannot be played.
- Not every song has lyrics.
- A playlist holds up to 250 songs, the queue up to 300.

Unofficial app, not affiliated with YouTube or Google.

## Building

Needs [pspdev](https://github.com/pspdev/pspdev): run `make`. `tools/lihat.sh` runs a simulator on a computer, with `tools/server_uji.py` as a stand-in server. Code comments are in Indonesian.

## Libraries and sources

mbedTLS, FFmpeg (LGPL 2.1, only the H.264 decoder, see `lib/ffmpeg`), Helix AAC, miniz, stb_image, PSPSDK. Fonts: Inter, Poppins, Noto. Lyrics: LRCLIB and YouTube Music.
