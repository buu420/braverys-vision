#include "text.h"
#include <cwctype>
#include <unordered_map>
#include <mutex>
namespace a11y {
namespace {
std::mutex iconMutex;
std::uint32_t iconDevice=UINT32_MAX;
std::unordered_map<std::wstring,std::wstring> renderedIcons;
}
bool SetRenderedIconName(std::uint32_t device,const std::wstring& tag,const std::wstring& name) {
    if(tag.empty()||tag.size()>96)return false;
    std::lock_guard<std::mutex> lock(iconMutex);
    if(device!=iconDevice){renderedIcons.clear();iconDevice=device;}
    if(name.empty())return renderedIcons.erase(tag)!=0;
    auto found=renderedIcons.find(tag);
    if(found!=renderedIcons.end()&&found->second==name)return false;
    if(renderedIcons.size()>1024)renderedIcons.clear();
    renderedIcons[tag]=name;return true;
}
static std::wstring IconName(std::wstring name,bool* unresolvedGlyph) {
    {
        std::lock_guard<std::mutex> lock(iconMutex);
        auto found=renderedIcons.find(name);if(found!=renderedIcons.end())return found->second;
    }
    if(unresolvedGlyph)*unresolvedGlyph=true;
    static const std::unordered_map<std::wstring,std::wstring> names = {
        {L"BUTTON_UP",L"Up"},{L"BUTTON_DOWN",L"Down"},{L"BUTTON_LEFT",L"Left"},{L"BUTTON_RIGHT",L"Right"},
        {L"BUTTON_LSTICK",L"left stick"},{L"BUTTON_RSTICK",L"right stick"},
        {L"BUTTON_L3",L"L3"},{L"BUTTON_R3",L"R3"},
    };
    auto it=names.find(name);if(it!=names.end())return it->second;
    if(name.compare(0,7,L"BUTTON_")==0)name.erase(0,7);
    for(auto& ch:name)if(ch==L'_')ch=L' ';
    return name;
}
std::wstring CleanText(const std::wstring& text,bool* unresolvedGlyph) {
    if(unresolvedGlyph)*unresolvedGlyph=false;
    std::wstring expanded;
    for(size_t i=0;i<text.size();) {
        if(text[i]==L'^' && i+3<text.size() && iswdigit(text[i+1]) && iswdigit(text[i+2]) && text[i+3]==L'~') {
            size_t end=text.find(L'~',i+4);
            if(end!=std::wstring::npos) {
                std::wstring tag=text.substr(i+4,end-i-4);
                if(tag.compare(0,13,L"DRAW_TEXTURE,")==0) {
                    std::wstring name=tag.substr(13);auto comma=name.find(L',');if(comma!=std::wstring::npos)name.resize(comma);
                    expanded+=IconName(name,unresolvedGlyph);
                }
                i=end+1;continue;
            }
        }
        wchar_t ch=text[i++];
        if(ch==L'\r')continue;
        if(ch==L'\n') {
            while(!expanded.empty()&&iswspace(expanded.back()))expanded.pop_back();
            size_t next=i;bool paragraph=false;
            while(next<text.size()&&iswspace(text[next])){if(text[next]==L'\n')paragraph=true;++next;}
            // Single breaks are layout wrapping, including before acronyms or
            // proper names. Only a blank line supplies an extra sentence pause.
            if(paragraph&&next<text.size()&&!expanded.empty()&&expanded.back()!=L'.'&&expanded.back()!=L'?'&&expanded.back()!=L'!')expanded+=L'.';
            expanded+=L' ';i=next;continue;
        }
        if(ch>=32||ch==L'\t')expanded+=ch;
    }
    std::wstring result;bool space=false;
    for(wchar_t ch:expanded) {
        if(iswspace(ch)){space=!result.empty();continue;}
        if(space){result+=L' ';space=false;}
        result+=ch;
    }
    return result;
}
}
