# ArtSound

Load `FileSystem`, then `ArtSound`. A `Things::Sound` is a file-backed art asset
under `data/assets/sounds`. The library also accepts a `Tags::Path` containing a
`Text` folder when instantiated. The decoder recognizes WAV or Ogg Vorbis by
content and exposes mono or stereo interleaved signed 16-bit PCM. WAV uses
dr_wav; Ogg Vorbis uses Xiph's libvorbisfile with seekable memory callbacks.
Chained Vorbis streams must keep the same sample rate and channel count.

Flow scenes can declare ``Thing(name(`bell`), Sound(`bell.ogg`))`` using
the reflected `Sound` interface, just as an image scene declares `Image`.
Decoding and caching belong to the asset library; the sound does not play
until an audio consumer uses it.

```cpp
#include <Langulus/CppAPI/Sound.hpp>

auto root = Things::Thing::Root<false>("FileSystem", "ArtSound");
auto asset = root.CreatePart<Things::Sound>("bell.ogg");
auto& sound = asset.As<Things::Sound>();
auto format = sound.GetFormat();
auto stream = sound.OpenStream();
std::vector<int16_t> pcm(1024 * format.channels);
auto framesRead = stream->Read(pcm);
```

`SoundFormat::frames` and the return value of `Read` count frames, not individual
samples. Each stream has its own decoder and can rewind. The library caches the
encoded file in memory; streaming does not require decoding the entire file to
PCM. Release streams before unloading the module that created them.

The test fixtures are synthetic: `pulse.wav` contains 7,680 mono samples of
`128 * (i % 128) - 8192`; `tone.ogg` contains two sine waves (440 and 660 Hz).
Both run at 24 kHz. No external media or encoder is needed to run the tests.
