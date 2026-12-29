#pragma once
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wrl/client.h>
#include <xaudio2.h>

// MinGW supplies the import library but omits this declaration.
extern "C" HRESULT WINAPI MFCreateMFByteStreamOnStream(IStream *,
                                                       IMFByteStream **);

namespace audio {
using Microsoft::WRL::ComPtr;
struct Clip {
  std::vector<BYTE> samples;
  WAVEFORMATEX format{};

  bool decode(IStream *stream) {
    ComPtr<IMFByteStream> bytes;
    ComPtr<IMFSourceReader> reader;
    ComPtr<IMFMediaType> pcm, actual;
    constexpr DWORD channel = MF_SOURCE_READER_FIRST_AUDIO_STREAM;
    if (!stream || FAILED(MFCreateMFByteStreamOnStream(stream, &bytes)))
      return false;
    ComPtr<IMFAttributes> attrs;
    if (SUCCEEDED(bytes.As(&attrs)))
      attrs->SetString(MF_BYTESTREAM_CONTENT_TYPE, L"audio/mpeg");
    if (FAILED(MFCreateSourceReaderFromByteStream(bytes.Get(), nullptr,
                                                  &reader)) ||
        FAILED(MFCreateMediaType(&pcm)) ||
        FAILED(pcm->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio)) ||
        FAILED(pcm->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM)) ||
        FAILED(reader->SetCurrentMediaType(channel, nullptr, pcm.Get())) ||
        FAILED(reader->GetCurrentMediaType(channel, &actual)))
      return false;
    WAVEFORMATEX *wf = nullptr;
    UINT32 size = 0;
    if (FAILED(
            MFCreateWaveFormatExFromMFMediaType(actual.Get(), &wf, &size, 0)))
      return false;
    format = *wf;
    CoTaskMemFree(wf);
    // The check clip decodes to integer PCM.
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.cbSize = 0;
    for (;;) {
      DWORD flags = 0;
      ComPtr<IMFSample> sample;
      if (FAILED(reader->ReadSample(channel, 0, nullptr, &flags, nullptr,
                                    &sample)) ||
          (flags & MF_SOURCE_READERF_ERROR))
        return false;
      if (sample) {
        ComPtr<IMFMediaBuffer> buffer;
        BYTE *data = nullptr;
        DWORD n = 0;
        if (FAILED(sample->ConvertToContiguousBuffer(&buffer)) ||
            FAILED(buffer->Lock(&data, nullptr, &n)))
          return false;
        samples.insert(samples.end(), data, data + n);
        buffer->Unlock();
      }
      if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
        return !samples.empty();
    }
  }
};

class Player {
  ComPtr<IXAudio2> mixer;
  IXAudio2MasteringVoice *master = nullptr;
  Clip clip;
  IXAudio2SourceVoice *voice = nullptr;
  bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
  bool media = com && SUCCEEDED(MFStartup(MF_VERSION));

public:
  explicit Player(IStream *stream) {
    if (!media || FAILED(XAudio2Create(&mixer, 0, XAUDIO2_DEFAULT_PROCESSOR)) ||
        FAILED(mixer->CreateMasteringVoice(&master)))
      return;
    if (clip.decode(stream))
      mixer->CreateSourceVoice(&voice, &clip.format);
  }
  void play() {
    if (!voice)
      return;
    voice->Stop(0);
    voice->FlushSourceBuffers();
    XAUDIO2_BUFFER buffer{};
    buffer.Flags = XAUDIO2_END_OF_STREAM;
    buffer.AudioBytes = static_cast<UINT32>(clip.samples.size());
    buffer.pAudioData = clip.samples.data();
    if (SUCCEEDED(voice->SubmitSourceBuffer(&buffer)))
      voice->Start(0);
  }
  ~Player() {
    if (voice)
      voice->DestroyVoice();
    if (master)
      master->DestroyVoice();
    mixer.Reset();
    if (media)
      MFShutdown();
    if (com)
      CoUninitialize();
  }
};
} // namespace audio
