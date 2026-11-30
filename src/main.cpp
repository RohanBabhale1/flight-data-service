#include "FlightService.h"
#include <curl/curl.h>
#include <iostream>
int main(){if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK)return 1;int result=1;try{DataService data;RestServer server(data);result=server.run(std::stoi(env("CPP_PORT","8081")))?0:1;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';}curl_global_cleanup();return result;}
