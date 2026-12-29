#pragma once
#include "saturn.hpp"
#include <filesystem>
#include <fstream>
#include <map>
#include <iterator>
namespace saturn {
namespace fs=std::filesystem;
struct PresetEntry {fs::path path;std::string key,bank,name;};
// Scan on the UI thread only. Prefer valid installed files, falling back to the
// signed bundle when an installed factory preset is absent or unreadable.
inline std::vector<PresetEntry> scanPresets(const fs::path& installed,const fs::path& bundled){
    std::map<std::string,PresetEntry> entries;
    auto scan=[&](const fs::path& root){if(root.empty())return;std::error_code ec;fs::recursive_directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;while(!ec&&it!=end){auto path=it->path();if(it.depth()>8)it.disable_recursion_pending();std::error_code fileError;if(path.extension()==".saturn"&&it->is_regular_file(fileError)&&!fileError){auto relative=path.lexically_relative(root);auto key=relative.generic_string();if(!entries.count(key)){auto size=fs::file_size(path,fileError);if(!fileError&&size>=16&&size<=16384){std::ifstream in(path,std::ios::binary);std::vector<uint8_t> bytes(static_cast<size_t>(size));if(in.read(reinterpret_cast<char*>(bytes.data()),bytes.size())){Snapshot s;std::string error;if(decode(bytes.data(),bytes.size(),s,error)){auto part=relative.begin();std::string bank=std::next(part)==relative.end()?"User":part->string();entries.emplace(key,PresetEntry{path,key,bank,s.patch.name});}}}}}it.increment(ec);}};
    scan(installed);scan(bundled);std::vector<PresetEntry> result;for(auto& pair:entries)result.push_back(std::move(pair.second));std::stable_sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.bank<b.bank||(a.bank==b.bank&&a.key<b.key);});return result;
}
inline int presetIndex(const std::vector<PresetEntry>& entries,const std::string& name,const fs::path& preferred={}){for(size_t i=0;i<entries.size();++i)if(entries[i].name==name&&entries[i].path==preferred)return int(i);for(size_t i=0;i<entries.size();++i)if(entries[i].name==name)return int(i);return -1;}
inline int stepPreset(const std::vector<PresetEntry>& entries,int current,int direction,bool bank){int n=int(entries.size());if(!n||!direction)return -1;int step=direction>0?1:-1;if(current<0||current>=n){if(step>0)return 0;if(!bank)return n-1;int i=n-1;while(i>0&&entries[i-1].bank==entries[i].bank)--i;return i;}int lo=current,hi=current;while(lo>0&&entries[lo-1].bank==entries[current].bank)--lo;while(hi+1<n&&entries[hi+1].bank==entries[current].bank)++hi;if(!bank){int i=current+step;return i<lo?hi:i>hi?lo:i;}if(step>0)return (hi+1)%n;int i=lo==0?n-1:lo-1;while(i>0&&entries[i-1].bank==entries[i].bank)--i;return i;}
}
