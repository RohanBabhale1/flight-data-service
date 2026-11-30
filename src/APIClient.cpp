
#include "FlightService.h"
#include <curl/curl.h>
#include <iostream>
#include <cstdlib>
#include <memory>
#include <algorithm>
#include <cctype>

std::string env(const char* k, const char* fallback) {
    auto v = std::getenv(k);
    return v ? v : fallback;
}

namespace {

struct Reply {
    long status = 0;
    std::string body;
    int retry = 60;
};

size_t write(char* p, size_t s, size_t n, void* u) {
    auto& b = *static_cast<std::string*>(u);

    if (b.size() + s * n > 64 * 1024 * 1024)
        return 0;

    b.append(p, s * n);
    return s * n;
}

size_t header(char* p, size_t s, size_t n, void* u) {
    std::string h(p, s * n);
    auto pos = h.find(':');

    if (pos != std::string::npos) {
        auto k = h.substr(0, pos);

        for (auto& c : k)
            c = std::tolower((unsigned char)c);

        if (k == "retry-after" ||
            k == "x-rate-limit-retry-after-seconds") {
            try {
                static_cast<Reply*>(u)->retry =
                    std::clamp(
                        std::stoi(h.substr(pos + 1)),
                        1,
                        86400
                    );
            } catch (...) {}
        }
    }

    return s * n;
}

Reply request(
    const std::string& url,
    const std::string& bearer = {},
    const std::string& body = {}
) {
    std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>
        c(curl_easy_init(), curl_easy_cleanup);

    if (!c)
        throw ApiError(503, "HTTP initialization failed", 60);

    Reply r;
    curl_slist* raw = nullptr;
    char errorBuffer[CURL_ERROR_SIZE] = {};

    if (!bearer.empty()) {
        raw = curl_slist_append(
            raw,
            ("Authorization: Bearer " + bearer).c_str()
        );
    }

    if (!body.empty()) {
        raw = curl_slist_append(
            raw,
            "Content-Type: application/x-www-form-urlencoded"
        );
    }

    std::unique_ptr<
        curl_slist,
        decltype(&curl_slist_free_all)
    > headers(raw, curl_slist_free_all);

    curl_easy_setopt(c.get(), CURLOPT_URL, url.c_str());
    curl_easy_setopt(c.get(), CURLOPT_HTTPHEADER, raw);

    curl_easy_setopt(
        c.get(),
        CURLOPT_IPRESOLVE,
        CURL_IPRESOLVE_V4
    );

    curl_easy_setopt(c.get(), CURLOPT_WRITEFUNCTION, write);
    curl_easy_setopt(c.get(), CURLOPT_WRITEDATA, &r.body);

    curl_easy_setopt(c.get(), CURLOPT_HEADERFUNCTION, header);
    curl_easy_setopt(c.get(), CURLOPT_HEADERDATA, &r);

    curl_easy_setopt(c.get(), CURLOPT_CONNECTTIMEOUT, 10L);
    curl_easy_setopt(c.get(), CURLOPT_TIMEOUT, 15L);
    curl_easy_setopt(c.get(), CURLOPT_NOSIGNAL, 1L);

    curl_easy_setopt(
        c.get(),
        CURLOPT_USERAGENT,
        "Flightboard/3.0"
    );

    curl_easy_setopt(
        c.get(),
        CURLOPT_ERRORBUFFER,
        errorBuffer
    );

    if (!body.empty()) {
        curl_easy_setopt(
            c.get(),
            CURLOPT_POSTFIELDS,
            body.c_str()
        );
    }

    CURLcode result = curl_easy_perform(c.get());

    double dnsTime = 0;
    double connectTime = 0;
    double tlsTime = 0;
    double totalTime = 0;

    curl_easy_getinfo(
        c.get(), CURLINFO_NAMELOOKUP_TIME, &dnsTime
    );

    curl_easy_getinfo(
        c.get(), CURLINFO_CONNECT_TIME, &connectTime
    );

    curl_easy_getinfo(
        c.get(), CURLINFO_APPCONNECT_TIME, &tlsTime
    );

    curl_easy_getinfo(
        c.get(), CURLINFO_TOTAL_TIME, &totalTime
    );

    if (result != CURLE_OK) {
        std::cerr
            << "[OpenSky] Request failed"
            << " | URL: " << url
            << " | CURL code: " << static_cast<int>(result)
            << " | Error: " << curl_easy_strerror(result)
            << " | Details: " << errorBuffer
            << " | DNS: " << dnsTime << "s"
            << " | TCP: " << connectTime << "s"
            << " | TLS: " << tlsTime << "s"
            << " | Total: " << totalTime << "s"
            << std::endl;

        throw ApiError(
            503,
            "Unable to retrieve OpenSky data",
            60
        );
    }

    curl_easy_getinfo(
        c.get(),
        CURLINFO_RESPONSE_CODE,
        &r.status
    );

    std::cerr
        << "[OpenSky] Request completed"
        << " | URL: " << url
        << " | HTTP status: " << r.status
        << " | Total: " << totalTime << "s"
        << std::endl;

    return r;
}

std::string encode(const std::string& v) {
    auto p = curl_easy_escape(
        nullptr,
        v.c_str(),
        v.size()
    );

    if (!p)
        throw ApiError(503, "Credential encoding failed", 60);

    std::string out(p);
    curl_free(p);

    return out;
}

}

std::string APIClient::authenticate() {
    auto id = env("OPENSKY_CLIENT_ID");
    auto secret = env("OPENSKY_CLIENT_SECRET");

    if (id.empty() && secret.empty())
        return {};

    if (id.empty() || secret.empty())
        throw ApiError(
            503,
            "Both OpenSky credentials must be configured",
            60
        );

    if (!token.empty() && std::time(nullptr) < expiry)
        return token;

    auto r = request(
        "https://auth.opensky-network.org/auth/realms/"
        "opensky-network/protocol/openid-connect/token",
        {},
        "grant_type=client_credentials&client_id=" +
        encode(id) +
        "&client_secret=" +
        encode(secret)
    );

    if (r.status != 200)
        throw ApiError(
            503,
            "OpenSky authentication failed",
            r.retry
        );

    auto j = Json::parse(r.body);

    token = j.at("access_token").get<std::string>();

    expiry = std::time(nullptr) +
        std::max(0, j.at("expires_in").get<int>() - 60);

    return token;
}

Json APIClient::fetch() {
    auto bearer = authenticate();

    auto r = request(
        "https://opensky-network.org/api/states/all",
        bearer
    );

    if (r.status == 401 && !bearer.empty()) {
        token.clear();

        r = request(
            "https://opensky-network.org/api/states/all",
            authenticate()
        );
    }

    if (r.status != 200)
        throw ApiError(
            503,
            r.status == 429
                ? "OpenSky rate limit reached. Please try again later."
                : "OpenSky unavailable (HTTP " +
                    std::to_string(r.status) + ")",
            r.retry
        );

    return Json::parse(r.body);
}
