#include "FlightService.h"
#include <cmath>
#include <iostream>
void check(bool b){if(!b)throw std::runtime_error("Assertion failed");}
int main(){auto p=Json::parse(R"({"states":[["a"," TEST ","India",1,2,77.1,28.56,10000,false,200,0],["b",null,"India",1,2,null,null,null,false,null,null],["c","G","India",1,2,77.1,28.56,0,true,0,0]]})");auto f=DataService::parse(p);check(f.size()==3);check(f[0]["callsign"]=="TEST");check(f[0]["heading"]==0);check(f[0]["velocity_kmh"]==720);check(f[1]["altitude_m"].is_null());auto s=DataService::stats(f);check(s["airborne_flights"]==2);check(s["average_altitude_m"]==10000);check(DataService::distance(28.56,77.1,28.56,77.1)<0.001);check(DataService::airports().size()==5);check(DataService::parse(Json::parse(R"({"states":null})")).empty());bool rejected=false;try{DataService::parse(Json::object());}catch(const ApiError&){rejected=true;}check(rejected);std::cout<<"Flight unit checks passed\n";}
