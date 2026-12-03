/// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Sound.hpp"
#include <Langulus/Factory.hpp>
#include <map>

namespace SoundAssets {
   struct Library final : Things::ArtModule {
      using CTTI_Abstract = No;
      using CTTI_Bases = Things::ArtModule;
      using CTTI_Ability = Verbs::Create;

      Library(Runtime*, Neat const&);
      Encoded Load(Path const&) const;
      void Create(Verb& verb) { clips.Create(this, verb); }
      void RequestGarbageCollection() override {}
      void Teardown() override;

   private:
      TFactoryUnique<Clip> clips;
      mutable std::map<std::string, Encoded> files;
   };
}
