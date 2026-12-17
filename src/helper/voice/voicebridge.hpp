#pragma once

#include <httplib.h>
#include <nlohmann/json.hpp>
#include <string>

namespace Audiopad::Helpers
{
    inline bool sendVoicePitch(float semitones)
    {
        httplib::Client client("127.0.0.1", 8000);
        client.set_connection_timeout(0, 150000);
        client.set_read_timeout(0, 150000);
        client.set_write_timeout(0, 150000);

        const auto body = std::string("{\"pitch_shift\":") + std::to_string(semitones) + "}";
        const auto response = client.Post("/api/audiopad/pitch", body, "application/json");
        if (!response || response->status != 200)
        {
            return false;
        }

        const auto result = nlohmann::json::parse(response->body, nullptr, false);
        return result.is_object() && result.value("active_streams", 0) > 0;
    }
} // namespace Audiopad::Helpers
