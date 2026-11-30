#pragma once

#include <string>
#include <unordered_map>

#include <common/common_types.h>

#include "./var.h"



namespace fun_gate {


using std::string;
using std::unordered_map;


class DataMap {
public: // methods

    inline unordered_map<StringHash64, SceneVar> const& map () const {
        return namehash_var_map_;
    }

    inline size_t size () const {
        return namehash_var_map_.size();
    }

    inline bool has (char const* key) const {
        return has(hashString64(key));
    }
    inline bool has (StringHash64 key_hash) const {
        return namehash_var_map_.contains(key_hash);
    }

    inline SceneVar const& get (char const* key) const {
        return namehash_var_map_.at(hashString64(key));
    }
    inline SceneVar const& get (StringHash64 key_hash) const {
        return namehash_var_map_.at(key_hash);
    }

    inline SceneVar& get (char const* key)  {
        return namehash_var_map_.at(hashString64(key));
    }
    inline SceneVar& get (StringHash64 key_hash) {
        return namehash_var_map_[key_hash];
    }

    inline string get (char const* key, const char* default_val) const {
        return get(hashString64(key), default_val);
    }
    inline string get (StringHash64 key_hash, const char* default_val) const {
        if (namehash_var_map_.contains(key_hash) == false)
            return default_val;

        return namehash_var_map_.at(key_hash).as<string>();
    }

    inline string const& get (char const* key, string const& default_val) const {
        return get(hashString64(key), default_val);
    }
    inline string const& get (StringHash64 key_hash, string const& default_val) const {
        if (namehash_var_map_.contains(key_hash) == false)
            return default_val;

        return namehash_var_map_.at(key_hash).as<string>();
    }

    template <class T>
    inline T get (char const* key, T const& default_val) const {
        return get<T>(hashString64(key), default_val);
    }

    template <class T>
    inline T get (StringHash64 key_hash, T const& default_val) const {
        if (namehash_var_map_.contains(key_hash) == false)
            return default_val;

        return namehash_var_map_.at(key_hash).as<T>();
    }

    inline void set (char const* key, SceneVar const& value) {
        return set(hashString64(key), value);
    }
    inline void set (StringHash64 key_hash, SceneVar const& value) {
        namehash_var_map_[key_hash] = value;
    }

    inline void set (char const* key, char const* value) {
        return set(hashString64(key), value);
    }
    inline void set (StringHash64 key_hash, char const* value) {
        namehash_var_map_[key_hash] = SceneVar(string(value));
    }

    template <class T>
    inline void set (char const* key, T const& value) {
        return set<T>(hashString64(key), value);
    }

    template <class T>
    inline void set (StringHash64 key_hash, T const& value) {
        namehash_var_map_[key_hash] = SceneVar(value);
    }

    inline void remove (char const* key) {
        return remove(hashString64(key));
    }
    inline void remove (StringHash64 key_hash) {
        namehash_var_map_.erase(key_hash);
    }


private: // vars
    unordered_map<StringHash64, SceneVar> namehash_var_map_;
};


} // namespace fun_gate
