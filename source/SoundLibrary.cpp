/// SPDX-License-Identifier: GPL-3.0-or-later
#include "SoundLibrary.hpp"
#include <Langulus/Bytes.hpp>

namespace SoundAssets {
   Library::Library(Runtime* rt, Neat const& desc) : Downcastable {this}, Module {rt} {
      Path directory = "assets/sounds";
      if (auto folder = desc.GetTag<Tags::Path>())
         directory = folder->As<Text>();
      mFolder = rt->GetFolder(directory);
      LglsAssert(mFolder, "Cannot access sound asset directory", ": ", directory);
   }

   void Library::Teardown() {
      clips.Teardown();
      files.clear();
      mFolder.Reset();
   }

   Encoded Library::Load(Path const& path) const {
      auto file = mFolder->RelativeFile(path);
      LglsAssert(file and file->Exists(), "Sound file not found", ": ", path);
      const std::string key {Token(file->GetFilePath())};
      if (auto it = files.find(key); it != files.end())
         return it->second;
      auto bytes = std::make_shared<std::vector<uint8_t>>(file->GetBytesize());
      auto reader = file->NewReader();
      for (size_t read = 0; read < bytes->size();) {
         auto view = Bytes::FromBytes(bytes->data() + read, bytes->size() - read);
         const auto count = reader->Read(view);
         LglsAssert(count > 0 and count <= view.GetCount(), "Incomplete sound file", ": ", path);
         read += count;
      }
      files.emplace(key, bytes);
      return bytes;
   }
}

LANGULUS_DEFINE_MODULE(SoundAssets::Library, 9, "ArtSound",
   "WAV and Ogg Vorbis sound assets", "", Langulus::Things::ArtModule,
   Langulus::Things::Sound, SoundAssets::Clip)
