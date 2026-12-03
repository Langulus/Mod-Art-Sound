/// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Langulus/CppAPI/Sound.hpp>
#include <vector>

namespace SoundAssets
{
   using Encoded = std::shared_ptr<const std::vector<uint8_t>>;

   struct Decoder : Langulus::Things::SoundStream {
      Langulus::Things::SoundFormat format {};
      static std::unique_ptr<Decoder> Open(Encoded);
   };
}
