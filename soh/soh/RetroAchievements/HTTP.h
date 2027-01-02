#pragma once

#ifdef USE_RETROACHIEVEMENTS

#include <functional>
#include <string>

#include <rc_api_request.h>

namespace RetroAchievements::HTTP {

using Callback = std::function<void(int status, std::string body)>;
void Init(std::string userAgent);
void Request(std::string url, std::string postData, std::string contentType, Callback callback);
void Send(const rc_api_request_t& request, std::function<void(const rc_api_server_response_t&)> handler);
void Detach(std::function<void()> job);

} // namespace RetroAchievements::HTTP

#endif
