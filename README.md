# Pocket Studio
An OnionOS app for Miyoo Mini Plus. Four tracks play together on a shared 16-step clock. Four patterns store a sound and pitch or slice per step. Pattern 1 contains a starter groove.

Extract PocketStudio-MiyooMiniPlus.zip at the root of the OnionOS SD card and open Apps → Pocket Studio. Press Start to hear the groove. Select cycles through Sampler, Lead Synth, Sub Bass and Rhythm. The two new tracks start empty. To add a kick to the groove, press Select three times, move to step 1 and press A. The bright outline marks the step you are editing.

| Control | Action |
|---|---|
| Left / Right | Move the step cursor |
| Up / Down | Choose and hear a slice, note or drum |
| X | Sampler switches between eight equal slices and pitched playback of the full sample. Lead cycles triangle, pulse and saw. Bass cycles Round, Buzz and Hollow. Rhythm switches between short and long decay for kick, snare, hat or clave. |
| A / B / Y | Write selected sound to step / audition / erase step |
| Start / Select | Play or stop all tracks / switch instrument |
| L / R | Lower or raise tempo |
| R2 | Cycle patterns |
| Hold L2 for 1.25 seconds | Quit and let RetroArch save patterns and tempo |

When upgrading an installation with a custom Studio.wav, keep your copy of that file. Existing patterns retain their sampler and lead parts.

To use your own sample, replace App/PocketStudio/Studio.wav on the card with a mono 16-bit PCM WAV, 8–96 kHz, up to 40 seconds. Keep the filename so RetroArch can find the same save. Slices divide the file evenly, so eight equally spaced hits make a playable kit. Pitched mode plays the file from the beginning across one chromatic octave. Sampler, lead and bass each play one voice at a time. Different drum sounds can ring across adjacent steps.

Build with make and an ARM hard-float Linux cross compiler. Run the host check from the project directory with cc check.c -o /tmp/pocket-check && /tmp/pocket-check.
