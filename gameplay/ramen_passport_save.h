#pragma once
// RTPASSPORT 1: the Ramen Passport (district shops tasted). The mask lived
// only in Session, so an app restart emptied the passport, made Master
// Taster of the 508 reachable only inside one app session, and let the
// first-taste ticket grants repeat. Canonical decimal mask, FNV payload hash
// like the other records; loads fail closed and leave the destination alone.
#include "ramen_shops.h"
#include "restaurant.h" // mealHash
#include <charconv>
#include <cstdint>
#include <string>
namespace ramen {
inline constexpr unsigned kRamenPassportAllMask=(1u<<kDistrictShopCount)-1u;

inline std::string saveRamenPassport(unsigned tastedMask) {
 const std::string payload=std::to_string(tastedMask&kRamenPassportAllMask);
 return "RTPASSPORT 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}

inline bool loadRamenPassport(const std::string& text,unsigned& destination) {
 if(text.size()>128) return false;
 const auto nl=text.find('\n');
 if(nl==std::string::npos) return false;
 const std::string head=text.substr(0,nl), payload=text.substr(nl+1);
 const std::string prefix="RTPASSPORT 1 ";
 if(head.rfind(prefix,0)!=0) return false;
 const std::string hashText=head.substr(prefix.size());
 std::uint32_t hash{};
 if(hashText.empty() || (hashText.size()>1 && hashText[0]=='0')) return false;
 auto hr=std::from_chars(hashText.data(),hashText.data()+hashText.size(),hash);
 if(hr.ec!=std::errc{} || hr.ptr!=hashText.data()+hashText.size()) return false;
 if(mealHash(payload)!=hash) return false;
 unsigned mask{};
 if(payload.empty() || (payload.size()>1 && payload[0]=='0')) return false;
 auto pr=std::from_chars(payload.data(),payload.data()+payload.size(),mask);
 if(pr.ec!=std::errc{} || pr.ptr!=payload.data()+payload.size() || mask>kRamenPassportAllMask) return false;
 destination=mask;
 return true;
}
} // namespace ramen
