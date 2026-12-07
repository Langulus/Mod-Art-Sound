/// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Decoder.hpp"
#include <Langulus/LocalMemberAbilities.hpp>

namespace SoundAssets {
   using namespace Langulus;
   struct Library;

   struct Clip final : Things::Sound {
      using CTTI_Abstract = No;
      using CTTI_Bases = Things::Sound;
      using CTTI_Producer = Library;
      using CTTI_Files = Yes<"wav,ogg">;

      Clip(Library const*, Neat const&);
      Things::SoundFormat GetFormat() const noexcept override { return format; }
      std::unique_ptr<Things::SoundStream> OpenStream() const override { return Decoder::Open(bytes); }
      void Teardown() override {
         ProducedFrom<Things::ArtModule>::Teardown();
         Part::Teardown();
      }

   private:
      Encoded bytes;
      Things::SoundFormat format;
   };
}
