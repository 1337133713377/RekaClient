#include "Http.hpp"

#include <memory>

#include <curl/curl/curl.h>

#include <Utils/BackgroundTasks.hpp>
#include <Utils/Logger/Logger.hpp>

namespace {
    /// Nothing the client asks for is bigger than this.
    constexpr size_t maxBodySize = 32 * 1024 * 1024;

    size_t receive(const char* data, const size_t size, const size_t count, void* body) {
        auto& target = *static_cast<std::string*>(body);
        const size_t length = size * count;
        if (target.size() + length > maxBodySize) return 0; // Makes curl stop

        target.append(data, length);
        return length;
    }

    /// curl calls this about once per second. Any other answer than 0 cancels the request.
    int checkShutdown(void*, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
        return BackgroundTasks::isStopping() ? 1 : 0;
    }
}

Http::Response Http::send(const Request& request) {
    static const bool isReady = curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK;

    const std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> curl(isReady ? curl_easy_init() : nullptr, &curl_easy_cleanup);
    if (!curl) {
        LOG_ERROR("Web requests are not available");
        return {};
    }

    curl_slist* headerList = nullptr;
    for (const std::string& header : request.headers) headerList = curl_slist_append(headerList, header.c_str());
    const std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers(headerList, &curl_slist_free_all);

    Response response;
    curl_easy_setopt(curl.get(), CURLOPT_URL, request.url.c_str());
    curl_easy_setopt(curl.get(), CURLOPT_PROTOCOLS_STR, "http,https");
    curl_easy_setopt(curl.get(), CURLOPT_REDIR_PROTOCOLS_STR, "http,https");
    curl_easy_setopt(curl.get(), CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl.get(), CURLOPT_MAXREDIRS, 5L);
    curl_easy_setopt(curl.get(), CURLOPT_USERAGENT, "Rekaclient");
    curl_easy_setopt(curl.get(), CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(curl.get(), CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl.get(), CURLOPT_CONNECTTIMEOUT, 5L);
    curl_easy_setopt(curl.get(), CURLOPT_TIMEOUT, request.timeoutSeconds);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, &receive);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &response.body);
    curl_easy_setopt(curl.get(), CURLOPT_XFERINFOFUNCTION, &checkShutdown);
    curl_easy_setopt(curl.get(), CURLOPT_NOPROGRESS, 0L);
    if (headers) curl_easy_setopt(curl.get(), CURLOPT_HTTPHEADER, headers.get());

    if (request.method != "GET") {
        curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(request.body.size()));
        curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDS, request.body.c_str());
        curl_easy_setopt(curl.get(), CURLOPT_CUSTOMREQUEST, request.method.c_str());
    }

    const CURLcode result = curl_easy_perform(curl.get());
    if (result == CURLE_OK) {
        curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &response.status);
        return response;
    }

    if (!BackgroundTasks::isStopping()) Logger::warn("A web request failed: {}", curl_easy_strerror(result));
    return {};
}
