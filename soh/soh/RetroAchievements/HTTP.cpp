#ifdef USE_RETROACHIEVEMENTS

#include "HTTP.h"

#include <atomic>
#include <cstdlib>
#include <filesystem>
#include <initializer_list>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <vector>

#include <curl/curl.h>

namespace RetroAchievements::HTTP {

namespace {

typedef struct Callbacks {
    std::shared_mutex mutex;
    bool stopped = false;
} Callbacks;
Callbacks& sCallbacks = *new Callbacks;

std::string sUserAgent;

void Shutdown() {
    std::unique_lock lock(sCallbacks.mutex);
    sCallbacks.stopped = true;
}

typedef struct Response {
    int status;
    std::string body;
} Response;

size_t Append(char* data, size_t size, size_t count, void* userdata) {
    static_cast<std::string*>(userdata)->append(data, size * count);
    return size * count;
}

std::mutex& sIdleMutex = *new std::mutex;
std::vector<CURL*>& sIdle = *new std::vector<CURL*>;

CURL* TakeHandle() {
    {
        std::lock_guard lock(sIdleMutex);
        if (!sIdle.empty()) {
            CURL* curl = sIdle.back();
            sIdle.pop_back();
            return curl;
        }
    }
    return curl_easy_init();
}

void ReturnHandle(CURL* curl) {
    curl_easy_reset(curl);
    std::lock_guard lock(sIdleMutex);
    sIdle.push_back(curl);
}

std::atomic<const char*> sSystemCertificateFile = nullptr;

const char* CertificateFile() {
    for (const char* name : { "CURL_CA_BUNDLE", "SSL_CERT_FILE" }) {
        if (const char* value = std::getenv(name); value != nullptr && value[0] != '\0') {
            return value;
        }
    }
    return sSystemCertificateFile;
}

// A libcurl packaged with a release looks for certificates where its build machine kept them
bool FindSystemCertificateFile() {
    for (const char* file : { "/etc/ssl/cert.pem",                  // macOS, Alpine, the BSDs
                              "/etc/ssl/certs/ca-certificates.crt", // Debian, Arch
                              "/etc/pki/tls/certs/ca-bundle.crt",   // Fedora
                              "/etc/ssl/ca-bundle.pem" }) {         // openSUSE
        std::error_code error;
        if (std::filesystem::exists(file, error)) {
            sSystemCertificateFile = file;
            return true;
        }
    }
    return false;
}

Response Fetch(const std::string& url, const std::string& postData, const std::string& contentType,
               const std::string& userAgent) {
    static std::once_flag sInit;
    std::call_once(sInit, [] { curl_global_init(CURL_GLOBAL_DEFAULT); });

    CURL* curl = TakeHandle();
    if (curl == nullptr) {
        return { 0, "Couldn't start libcurl." };
    }

    std::string body;
    curl_slist* headers = nullptr;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_USERAGENT, userAgent.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, Append);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    if (const char* file = CertificateFile()) {
        curl_easy_setopt(curl, CURLOPT_CAINFO, file);
    }
#if LIBCURL_VERSION_NUM >= 0x075500
    curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "http,https");
    curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS_STR, "https");
#else
    curl_easy_setopt(curl, CURLOPT_PROTOCOLS, (long)(CURLPROTO_HTTP | CURLPROTO_HTTPS));
    curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS, (long)CURLPROTO_HTTPS);
#endif
    if (!postData.empty()) {
        headers = curl_slist_append(headers, ("Content-Type: " + contentType).c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postData.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)postData.size());
    }

    CURLcode result = curl_easy_perform(curl);
    if (result == CURLE_SSL_CACERT_BADFILE && CertificateFile() == nullptr && FindSystemCertificateFile()) {
        curl_easy_setopt(curl, CURLOPT_CAINFO, CertificateFile());
        result = curl_easy_perform(curl);
    }
    long status = 0;
    if (result == CURLE_OK) {
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    } else {
        body = std::string("Couldn't reach the server (") + curl_easy_strerror(result) + ").";
        if (result == CURLE_SSL_CACERT_BADFILE) {
            body += " Set SSL_CERT_FILE to your system's certificate bundle.";
        }
    }
    curl_slist_free_all(headers);
    ReturnHandle(curl);

    return { (int)status, std::move(body) };
}

} // namespace

void Init(std::string userAgent) {
    sUserAgent = std::move(userAgent);
    std::atexit(Shutdown);
}

void Request(std::string url, std::string postData, std::string contentType, Callback callback) {
    std::thread([url = std::move(url), postData = std::move(postData), contentType = std::move(contentType),
                 userAgent = sUserAgent, callback = std::move(callback)] {
        Response response = Fetch(url, postData, contentType, userAgent);
        std::shared_lock lock(sCallbacks.mutex);
        if (!sCallbacks.stopped) {
            callback(response.status, std::move(response.body));
        }
    }).detach();
}

void Send(const rc_api_request_t& request, std::function<void(const rc_api_server_response_t&)> handler) {
    Request(request.url, request.post_data ? request.post_data : "", request.content_type ? request.content_type : "",
            [handler = std::move(handler)](int status, std::string body) {
                rc_api_server_response_t response = {};
                response.body = body.c_str();
                response.body_length = body.size();
                response.http_status_code = status != 0 ? status : RC_API_SERVER_RESPONSE_RETRYABLE_CLIENT_ERROR;
                handler(response);
            });
}

void Detach(std::function<void()> job) {
    std::thread([job = std::move(job)] {
        std::shared_lock lock(sCallbacks.mutex);
        if (!sCallbacks.stopped) {
            job();
        }
    }).detach();
}

} // namespace RetroAchievements::HTTP

#endif
