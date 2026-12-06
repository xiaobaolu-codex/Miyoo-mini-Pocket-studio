# Pocket Studio
An OnionOS app for Miyoo Mini Plus. Both tracks play together on a shared 16-step clock. Four patterns store a sound and pitch or slice per step. Pattern 1 contains a starter groove.

Extract PocketStudio-MiyooMiniPlus.zip at the root of the OnionOS SD card and open Apps → Pocket Studio. Press Start to hear the groove. Select switches between the sampler and lead. The bright outline marks the step you are editing.

| Control | Action |
|---|---|
| Left / Right | Move the step cursor |
| Up / Down | Choose and hear a slice or note |
| X | Sampler switches between eight equal slices and pitched playback of the full sample. Lead cycles triangle, pulse and saw. |
| A / B / Y | Write selected sound to step / audition / erase step |
| Start / Select | Play or stop both tracks / switch instrument |
| L / R | Lower or raise tempo |
| R2 | Cycle patterns |
| Hold L2 for 1.25 seconds | Quit and let RetroArch save patterns and tempo |

To use your own sample, replace App/PocketStudio/Studio.wav on the card with a mono 16-bit PCM WAV, 8–96 kHz, up to 40 seconds. Keep the filename so RetroArch can find the same save. Slices divide the file evenly, so eight equally spaced hits make a playable kit. Pitched mode plays the file from the beginning across one chromatic octave. Each track plays one voice at a time.

Build with make and an ARM hard-float Linux cross compiler. Run the host check from the project directory with cc check.c -o /tmp/pocket-check && /tmp/pocket-check.
