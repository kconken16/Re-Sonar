<div align="center">

**English** · [Español](README.es.md)

<img src="docs/banner.png" alt="Re-Sonar. Your sound. Your devices. No limits. Works with GameDAC Gen 2." width="100%">

**A virtual audio mixer for Windows that lets you use any device you own.**<br>
Music, games, chat and media, each with its own fader, effects and output. Any brand.

<img src="docs/b-version.svg" alt="version 0.9.2 beta"> <img src="docs/b-windows.svg" alt="Windows 11"> <img src="docs/b-dac.svg" alt="GameDAC Gen 2"> <img src="docs/b-precio.svg" alt="price: free"> <img src="docs/b-codigo.svg" alt="C++17">

<a href="https://ko-fi.com/keconken"><img src="docs/kofi.svg" alt="Buy me a coffee on Ko-fi" height="40"></a>

</div>

> [!WARNING]
> Re-Sonar is in beta and may have bugs. If something fails, open an [issue](../../issues). The installer is in English and Spanish. The app itself is in Spanish for now.

## Why I made it
My friends and I were tired of Sonar deciding what we could do with our own gear. I wanted a mixer that takes whatever I plug in, whether it's a DAC, a USB headset, some earbuds or plain speakers, and lets me send each sound where I want.

So I made one. It's for my friends, and for everyone in the community who feels the same way.

## See it in action
<img src="docs/demo.gif" alt="Moving a fader, dragging an app to another channel, choosing a device per channel, calibrating the microphone and changing the GameDAC screen" width="100%">

## Every sound where you want it
<img src="docs/flujo.gif" alt="Spotify, Fortnite, Discord and YouTube go through their channels, and each channel changes device" width="100%">

Each app goes to a channel, and each channel plays on the device you choose. Music on the speakers and the game on your headset, at the same time. Drag an app to move it.

## Works with the SteelSeries GameDAC Gen 2
<img src="docs/dac.gif" alt="The screens Re-Sonar draws on the GameDAC Gen 2: mix, ChatMix, radar, needles, song, battery and waves" width="100%">

- **Its screen.** Fourteen designs: your mix, the song that's playing, a radar, needles, the time, your batteries, your PC, your own text, image or GIF. Rotate several if you like.
- **Its wheel.** ChatMix puts the channel you choose on one side and everything else on the other. Headset not plugged into the DAC? Its wheel can still move your mix or General.
- **Its settings.** Sidetone, gain, microphone volume, brightness and rear output, from the app.
- **Its volume.** The Windows volume does nothing on this DAC. Re-Sonar makes it work.

> [!NOTE]
> Close SteelSeries GG first: only one program can control the DAC at a time. The screen is tested on a real GameDAC Gen 2. The ChatMix wheel is still being tuned in this beta. The DAC of the Arctis Nova Pro uses the same protocol, but nobody has tested it yet.

## A microphone that sounds like you
<img src="docs/microfono.png" alt="Microphone page with calibration, before and after recording, voice presets, equalizer and voice tone" width="100%">

- **Calibrate with one button.** Three seconds of silence and seven of talking. It sets your level and how much noise to remove, and you can undo it.
- **Hear the difference.** Record five seconds and play them with and without effects.
- **Noise removal that runs on your PC.** Your voice is never sent anywhere.
- **Voice presets.** Call, Natural, Deep voice, Radio, Podcast, Clear and more. Put one on a key or a mouse button.

## Always in sight
<img src="docs/addons.png" alt="Add-ons: floating battery and floating quick menu" width="100%">

- **Floating battery.** Your headset, mouse, keyboard, earbuds or controller, if they report it to Windows. It warns you when one runs low.
- **Floating quick menu.** Your faders on top of the game. Move them without leaving it.
- Each add-on has a gear to set its size, transparency and what it shows.

## How to use it
1. Download the installer from [Releases](../../releases).
2. Open it, choose English or Spanish and press **Install**. If Windows asks about a VB-Audio driver, accept it.
3. Restart if it asks you to. Re-Sonar opens and puts your apps in their channels.

> [!TIP]
> If Windows shows a blue warning, click **More info > Run anyway**. It appears because the installer isn't signed.

New versions show up inside the app. It downloads them from this page and checks that the file is identical to the published one before installing.

## What does it do?
| | |
|---|---|
| **Channels** | General plus up to 4 channels with their own name, color, icon and device |
| **Microphones** | Up to 2, each with its own effects |
| **Equalizer** | 8 bands per channel, microphone and headset, with presets |
| **Space** | 3D, 8D, bass, width, reverb and voices per channel |
| **Headsets** | A sound profile for each one |
| **Scenes** | Save the whole mix and bring it back with a click |
| **Sound pads** | Twelve sounds for your friends to hear, or only you |
| **Fixed output** | If another program changes your output, Re-Sonar puts it back |
| **Shortcuts** | Mute, volume, quick menu and voice presets from any game |
| **Appearance** | Graphite, OLED or Glass. Drag the side sections into your own order |

## What does it work with?
| | |
|---|---|
| **System** | Windows 11. Not tested on Windows 10 |
| **Sound devices** | Any that Windows recognizes: USB, Bluetooth, jack, HDMI or DAC |
| **GameDAC Gen 2** | Screen, wheel, volume and settings |
| **Battery** | Logitech PRO X 2 LIGHTSPEED, some Pulsar mice, Xbox controllers and Bluetooth devices whose battery shows in Windows |

## FAQ
**Do I need SteelSeries GG or Sonar?**
No. If you have a GameDAC, keep GG closed while you use Re-Sonar.

**Do I need a SteelSeries device?**
No. The GameDAC features are an extra.

**What does the installer add to my PC?**
Re-Sonar and the VB-Audio virtual cables, which it downloads from the VB-Audio website. The cables are what let each app go its own way.

**Does it use the internet?**
Only to download the cables when installing and to check for new versions here. You can turn that check off. It doesn't send your audio or your data.

**How do I uninstall it?**
From Windows Settings > Apps. The VB-Audio cables stay, in case another program uses them.

**Where are my settings?**
In `%APPDATA%\Re-Sonar`, on your PC. You can export them from Settings.

## Build it from source (developers)
> [!NOTE]
> You don't need this to use Re-Sonar. It creates the `.exe` from Linux or WSL.

```bash
sudo apt install g++-mingw-w64-x86-64 python3
git clone https://github.com/kconken16/Re-Sonar
cd Re-Sonar
bash build.sh          # out/Re-Sonar.exe
```

`instalador.sh` also needs `out/ruido.zip`, with the noise removal library built from [`ruido`](ruido). The images on this page come from [`docs/diseno`](docs/diseno) and show the real interface with sample data.

## Support the project
I make these tools in my free time and share them for free. If Re-Sonar is useful to you, you can buy me a coffee.

<a href="https://ko-fi.com/keconken"><img src="docs/kofi.svg" alt="Buy me a coffee on Ko-fi" height="40"></a>

No coffee? A star or sharing it with a friend helps too.

## Credits
The virtual cables are by [VB-Audio](https://vb-audio.com), which offers them as donationware. If you use them, consider supporting them. Everything else I relied on is in [THIRD_PARTY.md](THIRD_PARTY.md).

Made by [@kconken16](https://github.com/kconken16) with help from Claude. Not affiliated with SteelSeries or VB-Audio. SteelSeries, GameDAC and Arctis are trademarks of their owners.
