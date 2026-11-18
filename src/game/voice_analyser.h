// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/file_task_target.h"
#include <array>
#include <functional>
#include <string>
#include <string_view>

namespace HackerElite {
enum class VoiceAnalyserPhase { Awaiting, Recording, Analysing, Ready, Playing, DownloadStart, Downloading, Stored };
enum class VoiceAnalyserCaption { AwaitingVoice, AwaitingData, Recording, Analysing, Analysed, Playing, Played, Downloading, Downloaded };
struct VoiceSample {
    std::string name = " ", phone = " ";
    bool operator==(const VoiceSample &) const = default;
};
struct VoicePhoneObservation {
    enum class Stage { Other, Speaking, HungUp };
    std::string address;
    Stage stage;
    bool operator==(const VoicePhoneObservation &) const = default;
};
using VoiceAnalyserClock = std::function<double()>;
struct VoiceAnalyserState {
    VoiceAnalyserPhase phase = VoiceAnalyserPhase::Awaiting;
    VoiceAnalyserCaption caption = VoiceAnalyserCaption::AwaitingVoice;
    VoiceSample sample;
    bool followMouse = false;
    std::array<int, 25> waveform{};
    std::int32_t required = 0, completed = 0, percentage = 0;
    double deadline = 0, waveformTime = 0, observedTime = 0;
    bool operator==(const VoiceAnalyserState &) const = default;
};
enum class VoicePlaybackAction { None, Start, Finish };
struct VoiceAnalyserChange {
    VoiceAnalyserState state;
    std::optional<FileTargetPosition> sourcePosition;
    std::optional<std::int32_t> playVoice;
    VoicePlaybackAction playback = VoicePlaybackAction::None;
    bool refreshCaption = false;
};
class VoiceAnalyserCommit {
  public:
    virtual ~VoiceAnalyserCommit() = default;
    virtual bool current() const noexcept = 0;
    virtual void publish() noexcept = 0;
};
using VoicePlaybackPreparation = std::function<std::unique_ptr<VoiceAnalyserCommit>(VoicePlaybackAction, std::string_view)>;
class VoiceAnalyserPresentation {
  public:
    virtual ~VoiceAnalyserPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual double time() const = 0;
    virtual std::optional<VoicePhoneObservation> phone() const = 0;
    virtual std::unique_ptr<VoiceAnalyserCommit> prepare(const VoiceAnalyserChange &change) = 0;
};
} // namespace HackerElite
