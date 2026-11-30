#pragma once

#include <unordered_map>

#include <common/common_types.h>
#include <fun_tree/core/code_call_info.h>



namespace fun_gate {


using std::unordered_map;
using fun_tree::CodeCallInfo;


class FuncMap {
public: // methods
    inline void setFunc (StringHash64 name_hash, CodeCallInfo const& code_call_info) {
        namehash_codecallinfo_map_[name_hash] = code_call_info;
    }

    inline CodeCallInfo const* getFunc (StringHash64 name_hash) const {
        if (namehash_codecallinfo_map_.contains(name_hash) == false)
            return nullptr;

        return &namehash_codecallinfo_map_.at(name_hash);
    }


private: // vars
    unordered_map<StringHash64, CodeCallInfo> namehash_codecallinfo_map_;
};


} // namespace fun_gate
