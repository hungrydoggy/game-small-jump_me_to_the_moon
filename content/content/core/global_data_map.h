#pragma once

#include <string>
#include <unordered_map>

#include <common/common_types.h>
#include <var/var_convert.h>

#include "./var.h"



namespace fun_gate {


using std::string;
using std::unordered_map;


class GlobalDataMap {
public: // methods

    inline unordered_map<StringHash64, GlobalVar> const& map () const {
        return namehash_var_map_;
    }

    inline size_t size () const {
        return namehash_var_map_.size();
    }

    inline bool has (StringHash64 key_hash) const {
        return namehash_var_map_.contains(key_hash);
    }

    inline GlobalVar const& get (StringHash64 key_hash) const {
        return namehash_var_map_.at(key_hash);
    }

    inline GlobalVar& get (StringHash64 key_hash) {
        return namehash_var_map_[key_hash];
    }

    inline string get (StringHash64 key_hash, const char* default_val) const {
        if (namehash_var_map_.contains(key_hash) == false)
            return default_val;

        return namehash_var_map_.at(key_hash).as<string>();
    }

    inline string get (StringHash64 key_hash, string const& default_val) const {
        if (namehash_var_map_.contains(key_hash) == false)
            return default_val;

        return namehash_var_map_.at(key_hash).as<string>();
    }

    template <class T>
    T get (StringHash64 key_hash, T const& default_val) const {
        if (namehash_var_map_.contains(key_hash) == false)
            return default_val;

        return namehash_var_map_.at(key_hash).as<T>();
    }

    inline void set (StringHash64 key_hash, GlobalVar const& value) {
        namehash_var_map_[key_hash] = value;
    }

    inline void set (StringHash64 key_hash, char const* value) {
        namehash_var_map_[key_hash] = GlobalVar(string(value));
    }

    template <class T>
    void set (StringHash64 key_hash, T const& value) {
        if constexpr (var::is_basic_var<std::decay_t<T>>::value)
            namehash_var_map_[key_hash] = var::convertVar<GlobalVar>(value);
        else
            namehash_var_map_[key_hash] = GlobalVar(value);
    }

    inline void remove (StringHash64 key_hash) {
        namehash_var_map_.erase(key_hash);
    }


private: // vars
    unordered_map<StringHash64, GlobalVar> namehash_var_map_;
};


} // namespace fun_gate
