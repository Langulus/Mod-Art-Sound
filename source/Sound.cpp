/// SPDX-License-Identifier: GPL-3.0-or-later
#include "SoundLibrary.hpp"

namespace SoundAssets
{
   Clip::Clip(Library const* library, Neat const& desc)
      : Downcastable {this}, ProducedFrom {library, desc} {
      Path path;
      if (auto tag = desc.GetTag<Tags::Path>())
         path = tag->As<Text>();
      else if (auto paths = desc.GetData<Path>(); paths and paths->GetCount())
         path = (*paths)[0].As<Path>();
      else if (auto texts = desc.GetData<Text>(); texts and texts->GetCount())
         path = (*texts)[0].As<Text>();
      LglsAssert(path, "Sound requires a file path");
      bytes = library->Load(path);
      format = Decoder::Open(bytes)->format;
      Couple(desc);
   }
}
