/// SPDX-License-Identifier: GPL-3.0-or-later
#include "Decoder.hpp"
#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

#define DR_WAV_NO_STDIO
#define DR_WAV_IMPLEMENTATION
#include <dr_wav.h>
#define OV_EXCLUDE_STATIC_CALLBACKS
#include <vorbis/vorbisfile.h>

namespace SoundAssets
{
   namespace {
      struct Wave final : Decoder {
         Encoded bytes;
         drwav wav {};

         explicit Wave(Encoded input) : bytes {std::move(input)} {
            if (!drwav_init_memory(&wav, bytes->data(), bytes->size(), nullptr))
               throw std::runtime_error("Invalid WAV header");
            format = {wav.sampleRate, wav.channels, wav.totalPCMFrameCount};
         }
         ~Wave() override { drwav_uninit(&wav); }
         size_t Read(std::span<int16_t> out) override {
            if (out.empty() || out.size() % format.channels)
               throw std::invalid_argument("PCM destination must contain whole frames");
            return static_cast<size_t>(drwav_read_pcm_frames_s16(&wav, out.size() / format.channels, out.data()));
         }
         void Rewind() override {
            if (!drwav_seek_to_pcm_frame(&wav, 0))
               throw std::runtime_error("Cannot rewind WAV");
         }
      };

      struct Vorbis final : Decoder {
         Encoded bytes;
         long position = 0;

         static size_t ReadBytes(void* dst, size_t size, size_t count, void* src) noexcept {
            auto& in = *static_cast<Vorbis*>(src);
            if (!size) return 0;
            count = std::min(count, (in.bytes->size() - in.position) / size);
            std::memcpy(dst, in.bytes->data() + in.position, count * size);
            in.position += static_cast<long>(count * size);
            return count;
         }

         static int Seek(void* src, ogg_int64_t offset, int origin) noexcept {
            auto& in = *static_cast<Vorbis*>(src);
            const auto length = static_cast<long>(in.bytes->size());
            long base;
            switch (origin) {
            case SEEK_SET: base = 0; break;
            case SEEK_CUR: base = in.position; break;
            case SEEK_END: base = length; break;
            default: return -1;
            }
            if (offset < -base || offset > length - base) return -1;
            in.position = static_cast<long>(base + offset);
            return 0;
         }
         static long Tell(void* src) noexcept { return static_cast<Vorbis*>(src)->position; }

         struct Handle {
            OggVorbis_File file {};
            explicit Handle(Vorbis& input) {
               // vorbisfile's tell callback returns long, including on Win64.
               if (input.bytes->size() > std::numeric_limits<long>::max())
                  throw std::length_error("Ogg file exceeds seekable decoder capacity");
               if (int error = ov_open_callbacks(&input, &file, nullptr, 0, {ReadBytes, Seek, nullptr, Tell}))
                  throw std::runtime_error("Invalid Ogg Vorbis stream: " + std::to_string(error));
            }
            Handle(const Handle&) = delete;
            ~Handle() { ov_clear(&file); }
         } stream;

         explicit Vorbis(Encoded input) : bytes {std::move(input)}, stream {*this} {
            const auto* info = ov_info(&stream.file, 0);
            const auto frames = ov_pcm_total(&stream.file, -1);
            if (!info || info->rate <= 0 || !std::in_range<uint32_t>(info->rate) || frames <= 0)
               throw std::runtime_error("Invalid Vorbis stream format or duration");
            for (int i = 1; i < ov_streams(&stream.file); ++i) {
               const auto* link = ov_info(&stream.file, i);
               if (!link || link->rate != info->rate || link->channels != info->channels)
                  throw std::runtime_error("Vorbis format changes within a sound");
            }
            format = {static_cast<uint32_t>(info->rate), static_cast<uint32_t>(info->channels),
                      static_cast<uint64_t>(frames)};
         }
         size_t Read(std::span<int16_t> out) override {
            if (out.empty() || out.size() % format.channels)
               throw std::invalid_argument("PCM destination must contain whole frames");
            const size_t frameBytes = sizeof(int16_t) * format.channels;
            size_t filled = 0;
            while (filled < out.size_bytes()) {
               const size_t size = std::min<size_t>(out.size_bytes() - filled, std::numeric_limits<int>::max());
               const long n = ov_read(&stream.file, reinterpret_cast<char*>(out.data()) + filled,
                  static_cast<int>(size - size % frameBytes), std::endian::native == std::endian::big,
                  sizeof(int16_t), 1, nullptr);
               if (n < 0) throw std::runtime_error("Vorbis decode error: " + std::to_string(n));
               if (!n) break;
               filled += static_cast<size_t>(n);
            }
            return filled / frameBytes;
         }
         void Rewind() override {
            if (ov_pcm_seek(&stream.file, 0) != 0)
               throw std::runtime_error("Cannot rewind Vorbis stream");
         }
      };
   }

   std::unique_ptr<Decoder> Decoder::Open(Encoded bytes) {
      if (bytes->size() < 4)
         throw std::runtime_error("Truncated sound file");
      std::unique_ptr<Decoder> result;
      if (std::memcmp(bytes->data(), "OggS", 4) == 0)
         result = std::make_unique<Vorbis>(std::move(bytes));
      else
         result = std::make_unique<Wave>(std::move(bytes));
      if (!result->format.frames || !result->format.sampleRate ||
          (result->format.channels != 1 && result->format.channels != 2))
         throw std::runtime_error("Expected a non-empty mono or stereo sound");
      return result;
   }
}
