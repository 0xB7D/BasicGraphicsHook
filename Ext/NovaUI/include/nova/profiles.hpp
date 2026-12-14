#pragma once
#include "input.hpp"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

namespace Nova::Profiles
{
    namespace fs = std::filesystem;
    enum class Result { Ok, BadName, Missing, Invalid, Unsupported, StorageError };
    inline const char* Message(Result r)
    {
        switch (r)
        {
        case Result::Ok: return "Done";
        case Result::BadName: return "Use 1-48 letters, digits, spaces, hyphens or underscores";
        case Result::Missing: return "Profile not found";
        case Result::Invalid: return "Invalid profile or settings";
        case Result::Unsupported: return "Unsupported profile version";
        default: return "Profile storage unavailable";
        }
    }

    namespace Detail
    {
        inline bool Name(std::string_view s)
        {
            if (s.empty() || s.size()>48 || s.front()==' ' || s.back()==' ') return false;
            for (char c:s)
                if (!(c>='a' && c<='z') && !(c>='A' && c<='Z') && !(c>='0' && c<='9') &&
                    c!='_' && c!='-' && c!=' ') return false;
            return true;
        }

        inline fs::path Base()
        {
#ifdef _WIN32
            wchar_t* env=nullptr;
            size_t length=0;
            if (_wdupenv_s(&env,&length,L"LOCALAPPDATA")!=0 || !env) return {};
            fs::path root(env);
            std::free(env);
            if (root.is_absolute()) return root / "NovaUI" / "Profiles";
#else
            if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && fs::path(xdg).is_absolute())
                return fs::path(xdg) / "NovaUI" / "Profiles";
            if (const char* home = std::getenv("HOME"); home && fs::path(home).is_absolute())
                return fs::path(home) / ".config" / "NovaUI" / "Profiles";
#endif
            return {};
        }

        constexpr size_t Limit=256*1024;
        inline void AppendEscaped(std::string& out,std::string_view value)
        {
            for (char c:value)
            {
                if (c=='\\') out+="\\\\";
                else if (c=='\n') out+="\\n";
                else if (c=='\r') out+="\\r";
                else out+=c;
            }
        }
        inline bool Unescape(std::string_view text,std::string& value)
        {
            value.clear();
            for (size_t i=0;i<text.size();++i)
            {
                if (text[i]!='\\') { value+=text[i]; continue; }
                if (++i==text.size()) return false;
                if (text[i]=='n') value+='\n';
                else if (text[i]=='r') value+='\r';
                else if (text[i]=='\\') value+='\\';
                else return false;
            }
            return true;
        }

        inline Result Replace(const fs::path& path,const std::string& text)
        {
            std::error_code ec;
            fs::create_directories(path.parent_path(),ec);
            if (ec) return Result::StorageError;
            // Unique staging directory in the same folder, never truncate the destination.
            auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
            auto stage=path.parent_path()/("tmp-"+std::to_string(stamp));
            if (!fs::create_directory(stage,ec)) return Result::StorageError;
            const auto temp=stage/"new.tmp";
            std::ofstream out(temp,std::ios::binary);
            if (out) out.write(text.data(),static_cast<std::streamsize>(text.size()));
            out.close();
            if (out) fs::rename(temp,path,ec);
            bool ok=out.good() && !ec;
            fs::remove(temp,ec);
            fs::remove(stage,ec);
            return ok ? Result::Ok : Result::StorageError;
        }
    }

    class Archive
    {
        bool reading=false, valid=true;
        std::map<std::string,std::string> values;
        std::set<std::string> keys;
        bool known=false;

        static bool ValidKey(const std::string& key)
        {
            return !key.empty() && key.size()<=120 &&
                key.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-")==std::string::npos;
        }

        bool Start(const std::string& key)
        {
            if (!valid || !ValidKey(key)) return valid=false;
            if (!reading)
            {
                // The output map already tracks duplicate keys during writes.
                if (values.contains(key)) return valid=false;
                return true;
            }
            if (!keys.insert(key).second) return valid=false;
            if (!values.contains(key)) return false;
            known=true;
            return true;
        }

        template<class T> void Number(const std::string& key,T& value,T low,T high)
        {
            if (Start(key))
            {
                if (reading)
                {
                    const auto& text=values.at(key);
                    auto end=text.data()+text.size();
                    auto r=std::from_chars(text.data(),end,value);
                    if (r.ec!=std::errc{} || r.ptr!=end) valid=false;
                }
                else
                {
                    char buffer[64];
                    auto r=std::to_chars(buffer,buffer+sizeof buffer,value);
                    if (r.ec!=std::errc{}) valid=false;
                    else values[key]=std::string(buffer,r.ptr);
                }
            }
            if (!std::isfinite(value) || !(low<=value && value<=high)) valid=false;
        }

    public:
        void Field(const std::string& key,int& value,int low,int high) { Number(key,value,low,high); }
        void Field(const std::string& key,float& value,float low,float high) { Number(key,value,low,high); }
        void Field(const std::string& key,bool& value)
        {
            int raw=value ? 1 : 0;
            Number(key,raw,0,1);
            if (reading) value=raw!=0;
        }
        void Field(const std::string& key,std::string& value,size_t maxBytes=4096)
        {
            if (Start(key))
            {
                if (reading) value=std::move(values.at(key));
                else values[key]=value;
            }
            if (value.size()>maxBytes || value.find('\0')!=std::string::npos) valid=false;
        }
        void Field(const std::string& key,ImVec4& c)
        {
            if (reading)
            {
                const int parts=int(values.contains(key+".r"))+int(values.contains(key+".g"))+
                    int(values.contains(key+".b"))+int(values.contains(key+".a"));
                if (parts!=0 && parts!=4) { valid=false; return; }
            }
            Field(key+".r",c.x,0.f,1.f); Field(key+".g",c.y,0.f,1.f);
            Field(key+".b",c.z,0.f,1.f); Field(key+".a",c.w,0.f,1.f);
        }
        void Field(const std::string& key,Input::Binding& b)
        {
            int code=static_cast<int>(b.shortcut.key), mode=static_cast<int>(b.mode);
            // A missing binding takes its full default. Never mix a partially
            // serialized chord with unrelated fields from a newer default.
            if (reading)
            {
                const int parts=int(values.contains(key+".key"))+int(values.contains(key+".mode"))+
                    int(values.contains(key+".mods"))+int(values.contains(key+".direction"));
                if (parts!=0 && parts!=4) { valid=false; return; }
            }
            Field(key+".key",code,0,int(ImGuiKey_MouseWheelY));
            Field(key+".mods",b.shortcut.mods,0,int(ImGuiMod_Mask_));
            Field(key+".direction",b.shortcut.direction,-1,1);
            Field(key+".mode",mode,0,3);
            if (!valid) return;
            b.shortcut.key=static_cast<ImGuiKey>(code);
            b.mode=static_cast<Input::Mode>(mode);
            if (b.shortcut!=Input::Shortcut{} && !b.shortcut.Valid()) valid=false;
            if (reading) b.Reset();
        }
        void Require(bool condition) { valid=valid && condition; }

        template<class T> static Result Encode(T data,std::string& output)
        {
            Archive ar;
            data.Fields(ar);
            if (!ar.valid || ar.values.empty()) return Result::Invalid;
            std::string text="NOVA-PROFILE 1\n";
            for (const auto& [key,value]:ar.values)
            {
                text.append(key);
                text.push_back('=');
                Detail::AppendEscaped(text,value);
                text.push_back('\n');
                if (text.size()>Detail::Limit) return Result::Invalid;
            }
            text+="[end]\n";
            if (text.size()>Detail::Limit) return Result::Invalid;
            output.swap(text);
            return Result::Ok;
        }

        template<class T> static Result Decode(std::string_view text,T& data)
        {
            static_assert(std::is_nothrow_move_assignable_v<T>,"Profile values must support nonthrowing move assignment");
            if (text.size()>Detail::Limit || text.find('\0')!=std::string_view::npos) return Result::Invalid;
            Archive ar;
            ar.reading=true;
            bool header=false, ended=false;
            while (!text.empty())
            {
                auto pos=text.find('\n');
                auto line=text.substr(0,pos);
                text.remove_prefix(pos==text.npos ? text.size() : pos+1);
                if (line.ends_with('\r')) line.remove_suffix(1);
                if (!header)
                {
                    if (!line.starts_with("NOVA-PROFILE ")) return Result::Invalid;
                    if (line!="NOVA-PROFILE 1") return Result::Unsupported;
                    header=true;
                    continue;
                }
                if (line.empty()) continue;
                if (ended) return Result::Invalid;
                if (line=="[end]") { ended=true; continue; }
                auto split=line.find('=');
                if (split==line.npos) return Result::Invalid;
                std::string key(line.substr(0,split)),value;
                if (!ValidKey(key) || ar.values.contains(key)) return Result::Invalid;
                if (!Detail::Unescape(line.substr(split+1),value)) return Result::Invalid;
                ar.values.emplace(std::move(key),std::move(value));
            }
            if (!ended || ar.values.empty()) return Result::Invalid;
            T candidate{};
            candidate.Fields(ar);
            if (!ar.valid) return Result::Invalid;
            if (!ar.known) return Result::Invalid;
            data=std::move(candidate);
            return Result::Ok;
        }
    };

    class Store
    {
        fs::path folder;
        fs::path Path(std::string_view name) const
        {
            return folder/("profile-"+std::string(name)+".nui");
        }
    public:
        explicit Store(std::string_view app,fs::path base=Detail::Base())
        {
            if (Detail::Name(app) && base.is_absolute()) folder=base/("app-"+std::string(app));
        }
        Result List(std::vector<std::string>& names) const
        {
            if (folder.empty()) return Result::StorageError;
            std::error_code ec;
            std::vector<std::string> found;
            if (fs::exists(folder,ec))
            {
                fs::directory_iterator it(folder,ec),end;
                while (!ec && it!=end)
                {
                    auto file=it->path().filename().u8string();
                    std::string s(reinterpret_cast<const char*>(file.data()),file.size());
                    if (s.starts_with("profile-") && s.ends_with(".nui") && s.size()>12 &&
                        Detail::Name(s.substr(8,s.size()-12)) && it->is_regular_file(ec))
                        found.push_back(s.substr(8,s.size()-12));
                    if (!ec) it.increment(ec);
                }
            }
            if (ec) return Result::StorageError;
            std::sort(found.begin(),found.end());
            names.swap(found);
            return Result::Ok;
        }
        template<class T> Result Save(std::string_view name,const T& data) const
        {
            if (!Detail::Name(name)) return Result::BadName;
            if (folder.empty()) return Result::StorageError;
            std::string text;
            auto status=Archive::Encode(data,text);
            return status==Result::Ok ? Detail::Replace(Path(name),text) : status;
        }
        template<class T> Result Load(std::string_view name,T& data) const
        {
            if (!Detail::Name(name)) return Result::BadName;
            if (folder.empty()) return Result::StorageError;
            auto path=Path(name);
            std::error_code ec;
            auto length=fs::file_size(path,ec);
            if (ec) return ec==std::errc::no_such_file_or_directory ? Result::Missing : Result::StorageError;
            if (length==0 || length>Detail::Limit) return Result::Invalid;
            std::ifstream in(path,std::ios::binary);
            std::string text(static_cast<size_t>(length),'\0');
            if (!in.read(text.data(),static_cast<std::streamsize>(length)) ||
                in.peek()!=std::char_traits<char>::eof() || in.bad())
                return Result::StorageError;
            return Archive::Decode(text,data);
        }
        template<class T> Result Reset(std::string_view name,T& data) const
        {
            static_assert(std::is_nothrow_move_assignable_v<T>);
            T defaults{};
            auto status=Save(name,defaults);
            if (status==Result::Ok) data=std::move(defaults);
            return status;
        }
    };
}
