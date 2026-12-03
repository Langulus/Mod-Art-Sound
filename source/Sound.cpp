/// SPDX-License-Identifier: GPL-3.0-or-later
#include "Decoder.hpp"
#include <Langulus/Bytes.hpp>
#include <Langulus/Factory.hpp>
#include <Langulus/LocalMemberAbilities.hpp>
#include <map>
#include <stdexcept>

namespace SoundAssets
{
   using namespace Langulus;
   struct Library;

   struct Clip final : Things::Sound {
      using CTTI_Abstract = No;
      using CTTI_Bases = Things::Sound;
      using CTTI_Producer = Library;
      using CTTI_Files = Yes<"wav,ogg">;

      Encoded bytes;
      Things::SoundFormat format;

      Clip(Library const*, Neat const&);
      Things::SoundFormat GetFormat() const noexcept override { return format; }
      std::unique_ptr<Things::SoundStream> OpenStream() const override { return Decoder::Open(bytes); }
      void Teardown() override {
         ProducedFrom<Things::ArtModule>::Teardown();
         Part::Teardown();
      }
   };

   struct Library final : Things::ArtModule {
      using CTTI_Abstract = No;
      using CTTI_Bases = Things::ArtModule;
      TFactoryUnique<Clip> clips;
      mutable std::map<std::string, Encoded> files;

      Library(Runtime* rt, Neat const& desc) : Downcastable {this}, Module {rt} {
         Path directory = "assets/sounds";
         if (auto folder = desc.GetTag<Tags::Path>())
            directory = folder->As<Text>();
         mFolder = rt->GetFolder(directory);
         LglsAssert(mFolder, "Cannot access sound asset directory", ": ", directory);
      }
      void Create(Verb& verb) { clips.Create(this, verb); }
      void RequestGarbageCollection() override {}
      void Teardown() override {
         clips.Teardown();
         files.clear();
         mFolder.Reset();
      }
      Encoded Load(Path const& path) const {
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
   };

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

LANGULUS_DEFINE_MODULE(SoundAssets::Library, 9, "ArtSound",
   "WAV and Ogg Vorbis sound assets", "", Langulus::Things::ArtModule, SoundAssets::Clip)
