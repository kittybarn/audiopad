#pragma once

#include <core/global/globals.hpp>
#include <httplib.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>

namespace Audiopad::Helpers
{
    inline std::string decodeMyinstantsText(std::string value)
    {
        const std::pair<const char *, const char *> entities[] = {
            {"&amp;", "&"}, {"&quot;", "\""}, {"&#39;", "'"}, {"&#x27;", "'"}, {"&lt;", "<"}, {"&gt;", ">"}, {"&nbsp;", " "}};
        for (const auto &[entity, decoded] : entities)
        {
            std::size_t offset = 0;
            while ((offset = value.find(entity, offset)) != std::string::npos)
            {
                value.replace(offset, std::char_traits<char>::length(entity), decoded);
                offset += std::char_traits<char>::length(decoded);
            }
        }
        return value;
    }

    inline nlohmann::json myinstantsError(const std::string &message)
    {
        return {{"error", message}};
    }

    inline std::string searchMyinstants(const std::string &query)
    {
        if (query.empty() || query.size() > 100)
        {
            return myinstantsError("Enter a search phrase between 1 and 100 characters.").dump();
        }

        httplib::SSLClient client("www.myinstants.com", 443);
        client.set_connection_timeout(5, 0);
        client.set_read_timeout(15, 0);
        client.set_write_timeout(10, 0);
        client.set_default_headers({{"User-Agent", "AudioPad soundboard importer"}, {"Accept", "text/html"}});

        httplib::Params params{{"name", query}};
        auto response = client.Get("/en/search/", params, httplib::Headers{});
        if (!response || response->status != 200)
        {
            return myinstantsError("Myinstants could not be reached. Try again shortly.").dump();
        }

        const auto &html = response->body;
        nlohmann::json results = nlohmann::json::array();
        std::size_t cursor = 0;
        while (results.size() < 30)
        {
            const auto cardStart = html.find("<div class=\"instant\"", cursor);
            if (cardStart == std::string::npos)
            {
                break;
            }
            const auto nextCard = html.find("<div class=\"instant\"", cardStart + 1);
            const auto cardEnd = nextCard == std::string::npos ? html.size() : nextCard;

            const std::string playMarker = "onclick=\"play('";
            const auto playStart = html.find(playMarker, cardStart);
            const auto playEnd = playStart == std::string::npos ? std::string::npos : html.find('\'', playStart + playMarker.size());
            const auto linkClass = html.find("class=\"instant-link", playEnd);
            const auto linkStart = linkClass == std::string::npos ? std::string::npos : html.rfind("<a ", linkClass);
            const auto hrefStart = linkStart == std::string::npos ? std::string::npos : html.find("href=\"", linkStart);
            const auto hrefValueStart = hrefStart == std::string::npos ? std::string::npos : hrefStart + 6;
            const auto hrefEnd = hrefValueStart == std::string::npos ? std::string::npos : html.find('"', hrefValueStart);
            const auto titleStart = linkClass == std::string::npos ? std::string::npos : html.find('>', linkClass);
            const auto titleValueStart = titleStart == std::string::npos ? std::string::npos : titleStart + 1;
            const auto titleEnd = titleValueStart == std::string::npos ? std::string::npos : html.find("</a>", titleValueStart);

            if (playEnd == std::string::npos || linkClass >= cardEnd || hrefEnd == std::string::npos || titleEnd == std::string::npos)
            {
                cursor = cardEnd;
                continue;
            }

            std::string mediaPath = html.substr(playStart + playMarker.size(), playEnd - (playStart + playMarker.size()));
            std::string pagePath = html.substr(hrefValueStart, hrefEnd - hrefValueStart);
            std::string title = decodeMyinstantsText(html.substr(titleValueStart, titleEnd - titleValueStart));
            if (mediaPath.rfind("/media/sounds/", 0) == 0 && mediaPath.find("..") == std::string::npos &&
                mediaPath.size() <= 240 && pagePath.rfind("/en/instant/", 0) == 0 && !title.empty())
            {
                results.push_back({
                    {"title", title},
                    {"audioUrl", "https://www.myinstants.com" + mediaPath},
                    {"pageUrl", "https://www.myinstants.com" + pagePath},
                });
            }
            cursor = titleEnd + 4;
        }

        return nlohmann::json{{"results", results}, {"source", "https://www.myinstants.com/en/search/"}}.dump();
    }

    inline std::string downloadMyinstantsSound(
        const std::string &audioUrl, const std::string &pageUrl, const std::string &title, const std::uint32_t tabId)
    {
        constexpr const char *baseUrl = "https://www.myinstants.com";
        constexpr const char *audioPrefix = "https://www.myinstants.com/media/sounds/";
        constexpr std::uint64_t maxAudioBytes = 25ULL * 1024ULL * 1024ULL;
        if (audioUrl.rfind(audioPrefix, 0) != 0 || audioUrl.find("..") != std::string::npos ||
            audioUrl.find_first_of("?#") != std::string::npos || audioUrl.size() > 512 ||
            pageUrl.rfind("https://www.myinstants.com/en/instant/", 0) != 0 || pageUrl.find("..") != std::string::npos ||
            pageUrl.size() > 512 || title.empty() || title.size() > 240)
        {
            return myinstantsError("That Myinstants sound URL is not supported.").dump();
        }

        auto tab = Globals::gData.getTab(tabId);
        if (!tab)
        {
            return myinstantsError("Choose an existing soundboard folder first.").dump();
        }

        const std::string mediaPath = audioUrl.substr(std::char_traits<char>::length(baseUrl));
        std::filesystem::path sourceName = std::filesystem::u8path(mediaPath).filename();
        if (sourceName.empty() || sourceName.extension() != ".mp3")
        {
            return myinstantsError("This sound is not an MP3 file.").dump();
        }

        const auto folder = std::filesystem::u8path(tab->path);
        std::error_code fsError;
        std::filesystem::create_directories(folder, fsError);
        if (fsError || !std::filesystem::is_directory(folder))
        {
            return myinstantsError("The selected soundboard folder is not available.").dump();
        }

        std::string safeTitle = title;
        for (auto &character : safeTitle)
        {
            const auto byte = static_cast<unsigned char>(character);
            if (byte < 32 || character == '<' || character == '>' || character == ':' || character == '"' ||
                character == '/' || character == '\\' || character == '|' || character == '?' || character == '*')
            {
                character = '-';
            }
        }
        while (!safeTitle.empty() && (safeTitle.back() == ' ' || safeTitle.back() == '.')) safeTitle.pop_back();
        if (safeTitle.empty()) safeTitle = sourceName.stem().u8string();
        if (safeTitle.size() > 180)
        {
            std::size_t end = 180;
            while (end > 0 && (static_cast<unsigned char>(safeTitle[end]) & 0xC0) == 0x80) --end;
            safeTitle.resize(end);
        }
        auto destination = folder / std::filesystem::u8path("Myinstants - " + safeTitle + ".mp3");
        for (unsigned int duplicate = 2; std::filesystem::exists(destination); duplicate++)
        {
            destination = folder / std::filesystem::u8path("Myinstants - " + safeTitle + " (" + std::to_string(duplicate) + ").mp3");
        }
        const auto partial = folder / (destination.filename().u8string() + "." +
                                       std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".part");
        std::ofstream file(partial, std::ios::binary);
        if (!file.is_open())
        {
            return myinstantsError("Could not create a file in the selected soundboard folder.").dump();
        }

        httplib::SSLClient client("www.myinstants.com", 443);
        client.set_connection_timeout(5, 0);
        client.set_read_timeout(20, 0);
        client.set_write_timeout(10, 0);
        client.set_default_headers({{"User-Agent", "AudioPad soundboard importer"}, {"Accept", "audio/*,application/octet-stream"}});

        std::uint64_t bytesReceived = 0;
        bool tooLarge = false;
        bool isAudio = false;
        auto response = client.Get(
            mediaPath.c_str(),
            [&isAudio](const httplib::Response &headers) {
                const auto contentType = headers.get_header_value("Content-Type");
                isAudio = contentType.rfind("audio/", 0) == 0 || contentType == "application/octet-stream";
                return headers.status == 200 && isAudio;
            },
            [&file, &bytesReceived, &tooLarge, maxAudioBytes](const char *data, std::size_t length) {
                bytesReceived += length;
                if (bytesReceived > maxAudioBytes)
                {
                    tooLarge = true;
                    return false;
                }
                file.write(data, static_cast<std::streamsize>(length));
                return file.good();
            });
        file.close();

        if (!response || response->status != 200 || !isAudio || tooLarge || bytesReceived == 0 || !file.good())
        {
            std::filesystem::remove(partial, fsError);
            return myinstantsError(tooLarge ? "This sound exceeds the 25 MB download limit."
                                            : "The Myinstants sound could not be downloaded.")
                .dump();
        }

        std::filesystem::rename(partial, destination, fsError);
        if (fsError)
        {
            std::filesystem::remove(partial, fsError);
            return myinstantsError("Could not add the download to the soundboard folder.").dump();
        }

        const auto sourceInfoPath = std::filesystem::u8path(destination.u8string() + ".source.json");
        std::ofstream sourceInfo(sourceInfoPath, std::ios::binary);
        if (sourceInfo.is_open())
        {
            sourceInfo << nlohmann::json{{"title", title}, {"source_url", pageUrl}, {"audio_url", audioUrl}}.dump(2);
        }

        return nlohmann::json{{"ok", true}, {"name", destination.filename().u8string()}, {"tabId", tabId}}.dump();
    }
} // namespace Audiopad::Helpers
