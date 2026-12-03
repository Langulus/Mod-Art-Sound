/// SPDX-License-Identifier: GPL-3.0-or-later
#include <Langulus/CppAPI/Sound.hpp>
#include <Langulus/Testing.hpp>
#include <algorithm>
#include <array>

using namespace Langulus;

TEST_CASE("Sound assets expose independent frame-aligned PCM streams") {
   auto root = Things::Thing::Root<false>("FileSystem", "ArtSound");
   for (auto file : {"pulse.wav", "tone.ogg"}) {
      auto result = root.CreatePart<Things::Sound>(Text {file});
      REQUIRE(result.GetCount() == 1);
      auto& sound = result.As<Things::Sound>();
      const auto format = sound.GetFormat();
      const bool wave = Token {file} == "pulse.wav";
      REQUIRE(format.sampleRate == 24000);
      REQUIRE(format.channels == (wave ? 1 : 2));
      REQUIRE(format.frames == 7680);
      auto first = sound.OpenStream();
      auto second = sound.OpenStream();
      std::array<int16_t, 256> head, copy;
      REQUIRE(first->Read(head) == head.size() / format.channels);
      REQUIRE(second->Read(copy) == head.size() / format.channels);
      REQUIRE(copy == head);
      REQUIRE(std::ranges::any_of(head, [](auto s) { return s != 0; }));
      if (wave) {
         REQUIRE(head[0] == -8192);
         REQUIRE(head[1] == -8064);
      }
      size_t frames = head.size() / format.channels;
      while (const auto count = first->Read(copy)) frames += count;
      REQUIRE(frames == format.frames);
      REQUIRE(first->Read(copy) == 0);
      first->Rewind();
      REQUIRE(first->Read(copy) == head.size() / format.channels);
      REQUIRE(copy == head);
   }
   REQUIRE_THROWS(root.CreatePart<Things::Sound>("no-such-sound.wav"));
   REQUIRE_THROWS(root.CreatePart<Things::Sound>("invalid.ogg"));
}
