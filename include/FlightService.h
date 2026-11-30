#pragma once
#include <nlohmann/json.hpp>
#include <httplib.h>
#include <mutex>
#include <string>
#include <stdexcept>
#include <ctime>
using Json = nlohmann::json;
struct ApiError : std::runtime_error { int status, retry; ApiError(int s, std::string m, int r=0):std::runtime_error(m),status(s),retry(r){} };
std::string env(const char* key, const char* fallback="");
class APIClient {
    std::string token; std::time_t expiry=0;
    std::string authenticate();
public: Json fetch();
};
class DataService {
    APIClient client; std::mutex mutex; Json flights, sourceTime; std::time_t fetched=0, retryAt=0; std::string error; int ttl=120;
public: DataService(); Json snapshot(); static Json parse(const Json&); static Json airports(); static double distance(double,double,double,double); static Json stats(const Json&);
};
class RestServer {
    DataService& data; httplib::Server server;
    void handle(const httplib::Request&, httplib::Response&);
public: explicit RestServer(DataService&); bool run(int port);
};
