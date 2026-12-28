#pragma once

#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <vector>
#include <wrl/client.h>
#include <xaudio2.h>

// Available in mfplat, but omitted from some MinGW SDK headers.
extern "C" HRESULT WINAPI MFCreateMFByteStreamOnStream(IStream *,
                                                       IMFByteStream **);

// Decode the bundled clip once. Each playback has its own volume, independent
// of the user's device and the system mixer.
class BrilliantSound {
  Microsoft::WRL::ComPtr<IXAudio2> audio;
  IXAudio2MasteringVoice *output = nullptr;
  IXAudio2SourceVoice *voice = nullptr;
  std::vector<BYTE> pcm;

  void decode(IStream *stream) {
    using Microsoft::WRL::ComPtr;
    ComPtr<IMFByteStream> bytes;
    ComPtr<IMFSourceReader> reader;
    ComPtr<IMFMediaType> type, actual;
    constexpr DWORD track = MF_SOURCE_READER_FIRST_AUDIO_STREAM;
    if (FAILED(MFCreateMFByteStreamOnStream(stream, &bytes)) ||
        FAILED(MFCreateSourceReaderFromByteStream(bytes.Get(), nullptr,
                                                  &reader)) ||
        FAILED(MFCreateMediaType(&type)) ||
        FAILED(type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio)) ||
        FAILED(type->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM)) ||
        FAILED(reader->SetCurrentMediaType(track, nullptr, type.Get())) ||
        FAILED(reader->GetCurrentMediaType(track, &actual)))
      return;

    for (;;) {
      DWORD flags = 0;
      ComPtr<IMFSample> sample;
      if (FAILED(reader->ReadSample(track, 0, nullptr, &flags, nullptr,
                                    &sample)) ||
          (flags & MF_SOURCE_READERF_ERROR))
        return;
      if (sample) {
        ComPtr<IMFMediaBuffer> buffer;
        BYTE *data = nullptr;
        DWORD length = 0;
        if (FAILED(sample->ConvertToContiguousBuffer(&buffer)) ||
            FAILED(buffer->Lock(&data, nullptr, &length)))
          return;
        pcm.insert(pcm.end(), data, data + length);
        buffer->Unlock();
      }
      if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
        break;
    }

    WAVEFORMATEX *format = nullptr;
    UINT32 size = 0;
    if (!pcm.empty() && SUCCEEDED(MFCreateWaveFormatExFromMFMediaType(
                            actual.Get(), &format, &size, 0))) {
      audio->CreateSourceVoice(&voice, format);
      CoTaskMemFree(format);
    }
  }

public:
  void init(IStream *stream) {
    if (!stream ||
        FAILED(XAudio2Create(&audio, 0, XAUDIO2_DEFAULT_PROCESSOR)) ||
        FAILED(audio->CreateMasteringVoice(&output)) ||
        FAILED(MFStartup(MF_VERSION)))
      return;
    decode(stream);
    MFShutdown();
  }

  void update(int volume, bool play, bool playing) {
    if (!voice)
      return;
    voice->SetVolume(volume / 100.f);
    if (play || !playing || !volume) {
      voice->Stop();
      voice->FlushSourceBuffers();
    }
    if (play && volume && playing) {
      XAUDIO2_BUFFER buffer{};
      buffer.Flags = XAUDIO2_END_OF_STREAM;
      buffer.AudioBytes = static_cast<UINT32>(pcm.size());
      buffer.pAudioData = pcm.data();
      voice->SubmitSourceBuffer(&buffer);
      voice->Start();
    }
  }

  ~BrilliantSound() {
    if (voice)
      voice->DestroyVoice();
    if (output)
      output->DestroyVoice();
  }
};
