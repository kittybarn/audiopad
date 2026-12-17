#include "hotkeys.hpp"
#include <core/global/globals.hpp>
#include <cstdint>
#include <algorithm>
#include <atomic>
#include <helper/voice/voicebridge.hpp>
#if defined(_WIN32)
#include <Windows.h>
#endif

namespace Audiopad
{
    namespace traits
    {
        template <typename T> struct is_pair
        {
          private:
            static std::uint8_t test(...);
            template <typename O>
            static auto test(O *) -> decltype(std::declval<O>().first, std::declval<O>().second, std::uint16_t{});

          public:
            static const bool value = sizeof(test(reinterpret_cast<T *>(0))) == sizeof(std::uint16_t);
        };
    } // namespace traits
    namespace Objects
    {
        void Hotkeys::init()
        {
            listener = std::thread([this] { listen(); });
        }
        void Hotkeys::shouldNotify(bool status)
        {
            pressedKeys.clear();
            notify = status;
        }
        void Hotkeys::onKeyUp(int key)
        {
            if (notify && !pressedKeys.empty() &&
                std::find(pressedKeys.begin(), pressedKeys.end(), key) != pressedKeys.end())
            {
                Globals::gGui->onHotKeyReceived(pressedKeys);
                pressedKeys.clear();
            }
            else
            {
                pressedKeys.erase(std::remove_if(pressedKeys.begin(), pressedKeys.end(),
                                                 [key](const auto &item) { return key == item; }),
                                  pressedKeys.end());
            }
        }
        bool isCloseMatch(const std::vector<int> &pressedKeys, const std::vector<int> &keys)
        {
            if (pressedKeys.size() >= keys.size())
            {
                bool allMatched = true;
                for (const auto &key : keys)
                {
                    if (std::find(pressedKeys.begin(), pressedKeys.end(), key) == pressedKeys.end())
                    {
                        allMatched = false;
                    }
                }
                return allMatched;
            }
            return false;
        }
        template <typename T> std::optional<Sound> getBestMatch(const T &list, const std::vector<int> &pressedKeys)
        {
            std::optional<Sound> rtn;

            for (const auto &_sound : list)
            {
                const auto &sound = [&] {
                    if constexpr (traits::is_pair<std::decay_t<decltype(_sound)>>::value)
                    {
                        return _sound.second.get();
                    }
                    else
                    {
                        return _sound;
                    }
                }();

                if (sound.hotkeys.empty())
                    continue;

                if (sound.hotkeys == pressedKeys)
                {
                    rtn = sound;
                    break;
                }

                if (rtn && rtn->hotkeys.size() > sound.hotkeys.size())
                {
                    continue;
                }

                if (isCloseMatch(pressedKeys, sound.hotkeys))
                {
                    rtn = sound;
                }
            }
            return rtn;
        }
        void Hotkeys::onKeyDown(int key)
        {
            if (std::find(keysToPress.begin(), keysToPress.end(), key) != keysToPress.end())
            {
                return;
            }
            if (std::find(pressedKeys.begin(), pressedKeys.end(), key) == pressedKeys.end())
            {
                pressedKeys.emplace_back(key);
            }
            else
            {
                return;
            }

            if (notify)
            {
                return;
            }

            if (pressedKeys.size() == 1)
            {
                int pitchAction = 0;
#if defined(_WIN32)
                if (key == VK_SUBTRACT) pitchAction = -1;
                else if (key == VK_ADD) pitchAction = 1;
                else if (key == VK_MULTIPLY) pitchAction = 2;
#elif defined(__linux__)
                const auto keyName = getKeyName(key);
                if (keyName == "KP_Subtract") pitchAction = -1;
                else if (keyName == "KP_Add") pitchAction = 1;
                else if (keyName == "KP_Multiply") pitchAction = 2;
#endif
                if (pitchAction != 0)
                {
                    auto &pitch = Globals::gSettings.pitchTargetVoice ? Globals::gSettings.voicePitchSemitones :
                                                                       Globals::gSettings.soundboardPitchSemitones;
                    pitch = pitchAction == 2 ? 0 : std::clamp(pitch + pitchAction, -12, 12);
                    if (Globals::gSettings.pitchTargetVoice)
                    {
                        static std::atomic<std::uint64_t> voicePitchRequest{1};
                        const auto requestId = 0xF000000000000000ull + voicePitchRequest.fetch_add(1);
                        const auto voicePitch = pitch;
                        Globals::gQueue.push_unique(requestId, [voicePitch] {
                            Helpers::sendVoicePitch(static_cast<float>(voicePitch));
                        });
                    }
                    if (Globals::gGui)
                    {
                        Globals::gGui->onSettingsChanged();
                    }
                    return;
                }
            }

            const bool stopAllKey = pressedKeys.size() == 1 &&
#if defined(_WIN32)
                                    key == VK_DECIMAL;
#elif defined(__linux__)
                                    getKeyName(key) == "KP_Decimal";
#else
                                    false;
#endif
            if (stopAllKey)
            {
                Globals::gGui->stopSoundboards();
                return;
            }

            if (!Globals::gSettings.stopHotkey.empty() && (pressedKeys == Globals::gSettings.stopHotkey ||
                                                           isCloseMatch(pressedKeys, Globals::gSettings.stopHotkey)))
            {
                Globals::gGui->stopSounds();
                return;
            }

            std::optional<Sound> bestMatch;

            if (Globals::gSettings.tabHotkeysOnly)
            {
                if (Globals::gData.isOnFavorites)
                {
                    auto sounds = Globals::gData.getFavorites();
                    bestMatch = getBestMatch(sounds, pressedKeys);
                }
                else
                {
                    auto tab = Globals::gData.getTab(Globals::gSettings.selectedTab);
                    if (tab)
                    {
                        bestMatch = getBestMatch(tab->sounds, pressedKeys);
                    }
                }
            }
            else
            {
                auto scopedSounds = Globals::gSounds.scoped();
                bestMatch = getBestMatch(*scopedSounds, pressedKeys);
            }

            if (bestMatch)
            {
                auto pSound = Globals::gGui->playSound(bestMatch->id);
                if (pSound)
                {
                    Globals::gGui->onSoundPlayed(*pSound);
                }
            }
        }
        std::string Hotkeys::getKeySequence(const std::vector<int> &keys)
        {
            std::string rtn;
            for (const auto &key : keys)
            {
                rtn += getKeyName(key) + " + ";
            }
            if (!rtn.empty())
            {
                return rtn.substr(0, rtn.length() - 3);
            }
            return "";
        }
    } // namespace Objects
} // namespace Audiopad
