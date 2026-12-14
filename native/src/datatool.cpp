// ELanguageWPF - WPF数据工具：JSON/XML 路径查询（公用）
#include "elwp.h"
#include <string>
#include <vector>
#include <stdlib.h>
#include <stdio.h>

static const char* DataArg(INT nArgCount, PMDATA_INF pArgInf, INT index)
{
    if (nArgCount <= index || pArgInf == NULL || pArgInf[index].m_pText == NULL)
        return "";
    return pArgInf[index].m_pText;
}

// 解析入口同时接受文本和字节集：网页抓取通常返回 UTF-8 字节集；
// 非 UTF-8 模式下先转 GBK，保证后续路径/文本与 E 当前编码一致。
static const char* DataInput(INT nArgCount, PMDATA_INF pArgInf, INT index, std::string& storage)
{
    if (nArgCount <= index || pArgInf == NULL) return "";
    PMDATA_INF a = &pArgInf[index];
    DATA_TYPE dt = (DATA_TYPE)(a->m_dtDataType & ~DT_IS_ARY);
    if (dt == SDT_BIN && a->m_pBin != NULL)
    {
        const BYTE* p = a->m_pBin;
        INT size = *(const INT*)(p + sizeof(INT));
        if (size < 0) size = 0;
        storage.assign((const char*)(p + sizeof(INT) * 2), (size_t)size);
        if (!g_utf8Mode && size > 0)
        {
            int wn = MultiByteToWideChar(CP_UTF8, 0, storage.data(), size, NULL, 0);
            if (wn > 0)
            {
                std::vector<WCHAR> w((size_t)wn);
                MultiByteToWideChar(CP_UTF8, 0, storage.data(), size, w.data(), wn);
                int gn = WideCharToMultiByte(936, 0, w.data(), wn, NULL, 0, NULL, NULL);
                if (gn > 0)
                {
                    std::string gb((size_t)gn, 0);
                    WideCharToMultiByte(936, 0, w.data(), wn, &gb[0], gn, NULL, NULL);
                    storage.swap(gb);
                }
            }
        }
        return storage.c_str();
    }
    return DataArg(nArgCount, pArgInf, index);
}

static CUnit* DataUnit(PMDATA_INF pArgInf)
{
    if (pArgInf == NULL) return NULL;
    CUnit* u = UnitByIds(pArgInf[0].m_unit.m_dwFormID, pArgInf[0].m_unit.m_dwUnitID);
    return (u && u->kind == K_DATATOOL) ? u : NULL;
}

static bool XmlQueryText(const char* xml, const char* path, std::string& out);

static void JsonSkip(const char*& p)
{
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
}

static bool JsonString(const char*& p, std::string& out)
{
    if (*p != '"') return false;
    p++;
    while (*p && *p != '"')
    {
        if (*p == '\\')
        {
            p++;
            if (*p == 'n') out.push_back('\n');
            else if (*p == 't') out.push_back('\t');
            else if (*p == 'r') out.push_back('\r');
            else out.push_back(*p);
            if (*p) p++;
        }
        else out.push_back(*p++);
    }
    if (*p == '"') p++;
    return true;
}

static void JsonSkipValue(const char*& p)
{
    JsonSkip(p);
    if (*p == '"') { std::string s; JsonString(p, s); return; }
    if (*p == '{' || *p == '[')
    {
        char open = *p, close = (open == '{') ? '}' : ']';
        int depth = 0;
        while (*p)
        {
            if (*p == '"') { std::string s; JsonString(p, s); continue; }
            if (*p == open) depth++;
            else if (*p == close)
            {
                depth--;
                p++;
                if (depth == 0) return;
                continue;
            }
            p++;
        }
        return;
    }
    while (*p && *p != ',' && *p != '}' && *p != ']' && *p != ' ' &&
           *p != '\r' && *p != '\n' && *p != '\t') p++;
}

struct PathSeg
{
    std::string key;
    int index;
    bool isIndex;
};

static void ParsePath(const char* path, std::vector<PathSeg>& segs)
{
    std::string key;
    for (const char* p = path; ; p++)
    {
        if (*p == '.' || *p == '\0' || *p == '[')
        {
            if (!key.empty())
            {
                PathSeg s;
                s.key = key; s.index = 0; s.isIndex = false;
                segs.push_back(s);
                key.clear();
            }
            if (*p == '[')
            {
                int idx = atoi(p + 1);
                PathSeg s;
                s.index = idx; s.isIndex = true;
                segs.push_back(s);
                const char* close = strchr(p, ']');
                if (!close) break;
                p = close;
            }
            if (*p == '\0') break;
        }
        else key.push_back(*p);
    }
}

static bool JsonSeek(const char*& p, const std::vector<PathSeg>& segs, size_t n,
                     std::string& out, int mode);

static bool JsonObject(const char*& p, const std::vector<PathSeg>& segs, size_t n,
                       std::string& out, int mode)
{
    JsonSkip(p);
    if (*p != '{') return false;
    p++;
    JsonSkip(p);
    if (mode == 2 && n == segs.size())
    {
        int count = 0;
        while (*p && *p != '}')
        {
            std::string k;
            if (!JsonString(p, k)) break;
            count++;
            JsonSkip(p);
            if (*p == ':') p++;
            JsonSkipValue(p);
            JsonSkip(p);
            if (*p == ',') p++;
        }
        char buf[32];
        sprintf_s(buf, sizeof(buf), "%d", count);
        out = buf;
        return true;
    }
    while (*p && *p != '}')
    {
        std::string k;
        if (!JsonString(p, k)) return false;
        JsonSkip(p);
        if (*p == ':') p++;
        JsonSkip(p);
        if (n < segs.size() && !segs[n].isIndex && segs[n].key == k)
            return JsonSeek(p, segs, n + 1, out, mode);
        JsonSkipValue(p);
        JsonSkip(p);
        if (*p == ',') p++;
    }
    return false;
}

static bool JsonArray(const char*& p, const std::vector<PathSeg>& segs, size_t n,
                      std::string& out, int mode)
{
    JsonSkip(p);
    if (*p != '[') return false;
    p++;
    JsonSkip(p);
    if (mode == 1 && n == segs.size())
    {
        int count = 0;
        while (*p && *p != ']')
        {
            count++;
            JsonSkipValue(p);
            JsonSkip(p);
            if (*p == ',') p++;
        }
        char buf[32];
        sprintf_s(buf, sizeof(buf), "%d", count);
        out = buf;
        return true;
    }
    int index = 0;
    while (*p && *p != ']')
    {
        if (n < segs.size() && segs[n].isIndex && segs[n].index == index)
            return JsonSeek(p, segs, n + 1, out, mode);
        JsonSkipValue(p);
        index++;
        JsonSkip(p);
        if (*p == ',') p++;
    }
    return false;
}

static bool JsonSeek(const char*& p, const std::vector<PathSeg>& segs, size_t n,
                     std::string& out, int mode)
{
    JsonSkip(p);
    if (mode == 3 && n == segs.size()) return true;
    if (n < segs.size())
    {
        if (segs[n].isIndex) return JsonArray(p, segs, n, out, mode);
        return JsonObject(p, segs, n, out, mode);
    }
    if (*p == '"') return JsonString(p, out);
    if (*p == '{') return JsonObject(p, segs, n, out, mode);
    if (*p == '[') return JsonArray(p, segs, n, out, mode);
    const char* start = p;
    while (*p && *p != ',' && *p != '}' && *p != ']' && *p != ' ' &&
           *p != '\r' && *p != '\n' && *p != '\t') p++;
    out.assign(start, p - start);
    return true;
}

static BOOL JsonQuery(const char* json, const char* path, std::string& out, int mode)
{
    if (json == NULL || *json == 0) return FALSE;
    std::vector<PathSeg> segs;
    ParsePath(path ? path : "", segs);
    const char* p = json;
    return JsonSeek(p, segs, 0, out, mode) ? TRUE : FALSE;
}

static void DataStore(CUnit* u, const char* text, int kind)
{
    if (u->dataText) { free(u->dataText); u->dataText = NULL; }
    size_t n = text ? strlen(text) : 0;
    u->dataText = (char*)malloc(n + 1);
    if (u->dataText) memcpy(u->dataText, text, n + 1);
    u->dataKind = kind;
}

static void SetTextRet(PMDATA_INF pRet, const std::string& s)
{
    pRet->m_pText = CloneGbkText(s.c_str());
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_DataClear(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet; (void)nArgCount;
    CUnit* u = DataUnit(pArgInf);
    if (u && u->dataText) { free(u->dataText); u->dataText = NULL; }
    if (u) u->dataKind = 0;
}

extern "C" void __cdecl Cmd_DataJsonInt(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::string out;
    pRet->m_int = 0;
    if (u && u->dataKind == 1 && u->dataText &&
        JsonQuery(u->dataText, DataArg(nArgCount, pArgInf, 1), out, 0))
        pRet->m_int = atoi(out.c_str());
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_DataJsonDouble(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::string out;
    pRet->m_double = 0;
    if (u && u->dataKind == 1 && u->dataText &&
        JsonQuery(u->dataText, DataArg(nArgCount, pArgInf, 1), out, 0))
        pRet->m_double = atof(out.c_str());
    pRet->m_dtDataType = SDT_DOUBLE;
}

extern "C" void __cdecl Cmd_DataJsonBool(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::string out;
    pRet->m_bool = FALSE;
    if (u && u->dataKind == 1 && u->dataText &&
        JsonQuery(u->dataText, DataArg(nArgCount, pArgInf, 1), out, 0))
        pRet->m_bool = (out == "true" || out == "1") ? TRUE : FALSE;
    pRet->m_dtDataType = SDT_BOOL;
}

extern "C" void __cdecl Cmd_DataJsonExists(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::string out;
    pRet->m_bool = FALSE;
    if (u && u->dataKind == 1 && u->dataText &&
        JsonQuery(u->dataText, DataArg(nArgCount, pArgInf, 1), out, 3))
        pRet->m_bool = TRUE;
    pRet->m_dtDataType = SDT_BOOL;
}

extern "C" void __cdecl Cmd_DataXmlExists(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::string out;
    pRet->m_bool = FALSE;
    if (u && u->dataKind == 2 && u->dataText &&
        XmlQueryText(u->dataText, DataArg(nArgCount, pArgInf, 1), out))
        pRet->m_bool = TRUE;
    pRet->m_dtDataType = SDT_BOOL;
}

static bool XmlQueryText(const char* xml, const char* path, std::string& out);

extern "C" void __cdecl Cmd_DataParseJson(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::string storage;
    const char* text = DataInput(nArgCount, pArgInf, 1, storage);
    pRet->m_dtDataType = SDT_BOOL;
    pRet->m_bool = FALSE;
    if (u == NULL || text[0] == 0) return;
    DataStore(u, text, 1);
    pRet->m_bool = TRUE;
    pRet->m_dtDataType = SDT_BOOL;
}

extern "C" void __cdecl Cmd_DataJsonText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::string out;
    if (u && u->dataKind == 1 && u->dataText &&
        JsonQuery(u->dataText, DataArg(nArgCount, pArgInf, 1), out, 0))
        SetTextRet(pRet, out);
    else SetTextRet(pRet, "");
}

extern "C" void __cdecl Cmd_DataJsonArrayCount(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::string out;
    pRet->m_int = 0;
    if (u && u->dataKind == 1 && u->dataText &&
        JsonQuery(u->dataText, DataArg(nArgCount, pArgInf, 1), out, 1))
        pRet->m_int = atoi(out.c_str());
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_DataJsonMemberCount(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::string out;
    pRet->m_int = 0;
    if (u && u->dataKind == 1 && u->dataText &&
        JsonQuery(u->dataText, DataArg(nArgCount, pArgInf, 1), out, 2))
        pRet->m_int = atoi(out.c_str());
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_DataParseXml(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::string storage;
    const char* text = DataInput(nArgCount, pArgInf, 1, storage);
    pRet->m_dtDataType = SDT_BOOL;
    pRet->m_bool = FALSE;
    if (u == NULL || text[0] == 0) return;
    DataStore(u, text, 2);
    pRet->m_bool = TRUE;
    pRet->m_dtDataType = SDT_BOOL;
}

static bool XmlTagName(const char* p, std::string& name)
{
    if (*p != '<' || p[1] == '/' || p[1] == '!' || p[1] == '?') return false;
    p++;
    while (*p && *p != '>' && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n')
        name.push_back(*p++);
    return !name.empty();
}

static const char* XmlFindChild(const char* parent, const char* tag, int index)
{
    std::string closeTag = "</";
    closeTag += tag;
    const char* p = parent;
    int count = 0;
    while ((p = strchr(p, '<')) != NULL)
    {
        std::string name;
        if (XmlTagName(p, name) && name == tag)
        {
            if (count == index) return p;
            count++;
        }
        p++;
    }
    return NULL;
}

static bool XmlContent(const char* start, std::string& inner)
{
    const char* gt = strchr(start, '>');
    if (!gt) return false;
    std::string tag;
    const char* q = start + 1;
    while (*q && *q != '>' && *q != ' ' && *q != '\t' && *q != '\r' && *q != '\n')
        tag.push_back(*q++);
    std::string close = "</"; close += tag; close += ">";
    const char* end = strstr(gt + 1, close.c_str());
    if (!end) return false;
    inner.assign(gt + 1, end - gt - 1);
    return true;
}

static bool XmlQueryText(const char* xml, const char* path, std::string& out)
{
    std::vector<std::string> tags;
    std::vector<int> ids;
    std::string cur;
    for (const char* p = path; ; p++)
    {
        if (*p == '/' || *p == 0 || *p == '[')
        {
            if (!cur.empty())
            {
                tags.push_back(cur);
                ids.push_back(0);
                cur.clear();
            }
            if (*p == '[')
            {
                if (!ids.empty()) ids.back() = atoi(p + 1);
                while (*p && *p != ']') p++;
                if (*p == 0) break;
            }
            if (*p == 0) break;
        }
        else cur.push_back(*p);
    }
    if (tags.empty()) return false;
    const char* scope = xml;
    std::string inner;
    for (size_t i = 0; i < tags.size(); i++)
    {
        const char* node = XmlFindChild(scope, tags[i].c_str(), ids[i]);
        if (!node) return false;
        if (i + 1 == tags.size())
        {
            const char* gt = strchr(node, '>');
            if (!gt) return false;
            const char* end = strstr(gt + 1, ("</" + tags[i] + ">").c_str());
            if (!end) return false;
            out.assign(gt + 1, end - gt - 1);
            return true;
        }
        if (!XmlContent(node, inner)) return false;
        scope = inner.c_str();
    }
    return false;
}

extern "C" void __cdecl Cmd_DataXmlText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::string out;
    if (u && u->dataKind == 2 && u->dataText &&
        XmlQueryText(u->dataText, DataArg(nArgCount, pArgInf, 1), out))
        SetTextRet(pRet, out);
    else SetTextRet(pRet, "");
}

extern "C" void __cdecl Cmd_DataXmlAttr(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::string out;
    if (u && u->dataKind == 2 && u->dataText)
    {
        std::string path = DataArg(nArgCount, pArgInf, 1);
        std::string attr = DataArg(nArgCount, pArgInf, 2);
        size_t slash = path.find_last_of('/');
        std::string parent = slash == std::string::npos ? "" : path.substr(0, slash);
        std::string tag = slash == std::string::npos ? path : path.substr(slash + 1);
        int index = 0;
        size_t br = tag.find('[');
        if (br != std::string::npos) { index = atoi(tag.c_str() + br + 1); tag = tag.substr(0, br); }
        const char* scope = u->dataText;
        std::string inner;
        if (!parent.empty() && !XmlQueryText(u->dataText, parent.c_str(), inner)) scope = NULL;
        else if (!parent.empty()) scope = inner.c_str();
        const char* node = scope ? XmlFindChild(scope, tag.c_str(), index) : NULL;
        if (node)
        {
            const char* gt = strchr(node, '>');
            if (gt)
            {
                std::string tagText(node, gt - node);
                std::string needle = " " + attr + "=\"";
                size_t pos = tagText.find(needle);
                if (pos != std::string::npos)
                {
                    pos += needle.size();
                    size_t end = tagText.find('"', pos);
                    if (end != std::string::npos) out = tagText.substr(pos, end - pos);
                }
            }
        }
    }
    SetTextRet(pRet, out);
}

static void SetTextArrayRet(PMDATA_INF pRet, const std::vector<std::string>& values)
{
    size_t count = values.size();
    LPBYTE p = (LPBYTE)SysAlloc(sizeof(INT) * 2 + count * sizeof(DWORD));
    if (p == NULL)
    {
        pRet->m_pAryData = NULL;
        pRet->m_dtDataType = SDT_TEXT;
        return;
    }
    *(INT*)p = 1;
    *(INT*)(p + sizeof(INT)) = (INT)count;
    DWORD* ptrs = (DWORD*)(p + sizeof(INT) * 2);
    for (size_t i = 0; i < count; i++)
        ptrs[i] = (DWORD)(UINT_PTR)CloneGbkText(values[i].c_str());
    pRet->m_pAryData = p;
    pRet->m_dtDataType = SDT_TEXT;
}

static bool JsonExtractValue(const char*& p, std::string& out)
{
    JsonSkip(p);
    const char* start = p;
    if (*p == '"') return JsonString(p, out);
    if (*p == '{' || *p == '[')
    {
        JsonSkipValue(p);
        out.assign(start, p - start);
        return p > start;
    }
    while (*p && *p != ',' && *p != '}' && *p != ']' && *p != ' ' &&
           *p != '\r' && *p != '\n' && *p != '\t') p++;
    if (p == start) return false;
    out.assign(start, p - start);
    return true;
}

static void ParseFindPath(const char* path, std::vector<PathSeg>& segs)
{
    std::string key;
    for (const char* p = path; ; p++)
    {
        if (*p == '.' || *p == '\0' || *p == '[')
        {
            if (!key.empty())
            {
                PathSeg s;
                s.key = (key == "*") ? "*" : key;
                s.index = 0;
                s.isIndex = false;
                segs.push_back(s);
                key.clear();
            }
            if (*p == '[')
            {
                int idx = -1;
                const char* q = p + 1;
                if (*q == '*') idx = -1;
                else if (*q != ']') idx = atoi(q);
                PathSeg s;
                s.key = "";
                s.index = idx;
                s.isIndex = true;
                segs.push_back(s);
                const char* close = strchr(p, ']');
                if (!close) break;
                p = close;
            }
            if (*p == '\0') break;
        }
        else key.push_back(*p);
    }
}

static bool JsonFindValues(const char*& p, const std::vector<PathSeg>& segs, size_t n,
                           std::vector<std::string>& out)
{
    JsonSkip(p);
    if (n >= segs.size())
    {
        std::string v;
        if (!JsonExtractValue(p, v)) return false;
        out.push_back(v);
        return true;
    }
    if (*p == '{')
    {
        p++;
        JsonSkip(p);
        while (*p && *p != '}')
        {
            std::string key;
            if (!JsonString(p, key)) return false;
            JsonSkip(p);
            if (*p == ':') p++;
            JsonSkip(p);
            bool match = !segs[n].isIndex &&
                         (segs[n].key == "*" || segs[n].key == key);
            if (match)
                JsonFindValues(p, segs, n + 1, out);
            else
                JsonSkipValue(p);
            JsonSkip(p);
            if (*p == ',') p++;
        }
        if (*p == '}') p++;
        return true;
    }
    if (*p == '[')
    {
        p++;
        JsonSkip(p);
        int index = 0;
        while (*p && *p != ']')
        {
            bool match = segs[n].isIndex
                ? (segs[n].index < 0 || segs[n].index == index)
                : (segs[n].key == "*");
            if (match)
                JsonFindValues(p, segs, n + 1, out);
            else
                JsonSkipValue(p);
            index++;
            JsonSkip(p);
            if (*p == ',') p++;
        }
        if (*p == ']') p++;
        return true;
    }
    return false;
}

extern "C" void __cdecl Cmd_DataJsonFindValues(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::vector<std::string> values;
    if (u && u->dataKind == 1 && u->dataText)
    {
        std::vector<PathSeg> segs;
        ParseFindPath(DataArg(nArgCount, pArgInf, 1), segs);
        const char* p = u->dataText;
        if (segs.empty())
        {
            std::string v;
            if (JsonExtractValue(p, v)) values.push_back(v);
        }
        else
        {
            JsonFindValues(p, segs, 0, values);
        }
    }
    SetTextArrayRet(pRet, values);
}

struct XmlFindSeg
{
    std::string tag;
    int index;
};

static void ParseXmlFindPath(const char* path, std::vector<XmlFindSeg>& segs)
{
    std::string tag;
    for (const char* p = path; ; p++)
    {
        if (*p == '/' || *p == '\0' || *p == '[')
        {
            if (!tag.empty())
            {
                XmlFindSeg s;
                s.tag = (tag == "*") ? "*" : tag;
                s.index = 0;
                segs.push_back(s);
                tag.clear();
            }
            if (*p == '[')
            {
                int idx = -1;
                const char* q = p + 1;
                if (*q != '*' && *q != ']') idx = atoi(q);
                if (!segs.empty()) segs.back().index = idx;
                const char* close = strchr(p, ']');
                if (!close) break;
                p = close;
            }
            if (*p == '\0') break;
        }
        else tag.push_back(*p);
    }
}

static void XmlFindChildren(const char* scope, const XmlFindSeg& seg, std::vector<const char*>& nodes)
{
    const char* p = scope;
    int count = 0;
    while ((p = strchr(p, '<')) != NULL)
    {
        std::string name;
        if (XmlTagName(p, name) && (seg.tag == "*" || name == seg.tag))
        {
            if (seg.index < 0 || seg.index == count)
                nodes.push_back(p);
            count++;
        }
        p++;
    }
}

static void XmlFindValues(const char* scope, const std::vector<XmlFindSeg>& segs, size_t n,
                          std::vector<std::string>& out)
{
    if (n >= segs.size()) return;
    std::vector<const char*> nodes;
    XmlFindChildren(scope, segs[n], nodes);
    for (size_t i = 0; i < nodes.size(); i++)
    {
        std::string inner;
        if (!XmlContent(nodes[i], inner)) continue;
        if (n + 1 == segs.size())
            out.push_back(inner);
        else
            XmlFindValues(inner.c_str(), segs, n + 1, out);
    }
}

extern "C" void __cdecl Cmd_DataXmlFindValues(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    std::vector<std::string> values;
    if (u && u->dataKind == 2 && u->dataText)
    {
        std::vector<XmlFindSeg> segs;
        ParseXmlFindPath(DataArg(nArgCount, pArgInf, 1), segs);
        if (!segs.empty())
            XmlFindValues(u->dataText, segs, 0, values);
    }
    SetTextArrayRet(pRet, values);
}

extern "C" void __cdecl Cmd_DataXmlNodeCount(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = DataUnit(pArgInf);
    int count = 0;
    if (u && u->dataKind == 2 && u->dataText)
    {
        std::string path = DataArg(nArgCount, pArgInf, 1);
        size_t slash = path.find_last_of('/');
        std::string parent = slash == std::string::npos ? "" : path.substr(0, slash);
        std::string tag = slash == std::string::npos ? path : path.substr(slash + 1);
        const char* scope = u->dataText;
        std::string inner;
        if (!parent.empty())
        {
            if (XmlQueryText(u->dataText, parent.c_str(), inner)) scope = inner.c_str();
            else scope = NULL;
        }
        if (scope)
        {
            const char* p = scope;
            while ((p = strchr(p, '<')) != NULL)
            {
                std::string n;
                if (XmlTagName(p, n) && n == tag) count++;
                p++;
            }
        }
    }
    pRet->m_int = count;
    pRet->m_dtDataType = SDT_INT;
}
