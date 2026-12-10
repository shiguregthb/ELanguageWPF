// ELanguageWPF - zlib 压缩/解压 + 正则替换（全局命令）
//
// 输入输出都直接走指针（E 程序里本来就是大块内存），不经过 4KB 桥接文本，
// 所以 10-20MB 文本也能处理。真正的计算在托管侧（.NET）。
#include "elwp.h"

#include <string.h>

static char g_lastError[1024] = { 0 };
static INT  g_lastCount = 0;

// UTF-8 -> E 当前文本编码（UTF-8 模式下直接拷贝，GBK 模式下转换）
static void SetLastErrorText(const char* utf8)
{
    if (g_utf8Mode)
    {
        strncpy_s(g_lastError, sizeof(g_lastError), utf8 ? utf8 : "", _TRUNCATE);
        return;
    }

    g_lastError[0] = 0;
    if (utf8 == NULL || utf8[0] == 0)
        return;

    WCHAR w[512] = { 0 };
    if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, 512) <= 0)
        return;
    WideCharToMultiByte(936, 0, w, -1, g_lastError, sizeof(g_lastError), NULL, NULL);
}

// 字节集布局探测：易语言的字节集头有两种可能（不同版本/编译器差异）：
//   A：m_pBin -> [refcount][size][data]        （SDK CloneBinData 的做法）
//   B：m_pBin -> data，头在 data-8：[refcount][size][data]
// 这里两种都读一下，用 refcount==1 + 长度合理 来判断，避免解压全部失效。
static BOOL ProbeBin(PMDATA_INF a, INT n, INT i, const BYTE** data, INT* sizeOut, INT* refAOut, INT* lenAOut, INT* refBOut, INT* lenBOut)
{
    if (data) *data = NULL;
    if (sizeOut) *sizeOut = 0;
    if (refAOut) *refAOut = 0;
    if (lenAOut) *lenAOut = 0;
    if (refBOut) *refBOut = 0;
    if (lenBOut) *lenBOut = 0;
    if (a == NULL || n <= i || a[i].m_pBin == NULL)
        return FALSE;

    const BYTE* p = a[i].m_pBin;
    INT refA = 0, lenA = 0, refB = 0, lenB = 0;
    __try
    {
        refA = *(const INT*)p;
        lenA = *(const INT*)(p + sizeof(INT));
        refB = *(const INT*)(p - sizeof(INT) * 2);
        lenB = *(const INT*)(p - sizeof(INT));
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        refB = -1;
        lenB = -1;
    }

    const INT kMax = 512 * 1024 * 1024;
    BOOL okA = (refA == 1 && lenA > 0 && lenA <= kMax);
    BOOL okB = (refB == 1 && lenB > 0 && lenB <= kMax);

    if (refAOut) *refAOut = refA;
    if (lenAOut) *lenAOut = lenA;
    if (refBOut) *refBOut = refB;
    if (lenBOut) *lenBOut = lenB;

    if (okB && !okA)
    {
        if (data) *data = p;
        if (sizeOut) *sizeOut = lenB;
        return TRUE;
    }
    if (okA)
    {
        if (data) *data = p + sizeof(INT) * 2;
        if (sizeOut) *sizeOut = lenA;
        return TRUE;
    }
    if (lenA > 0 && lenA <= kMax)   // 兜底：按 A 解释
    {
        if (data) *data = p + sizeof(INT) * 2;
        if (sizeOut) *sizeOut = lenA;
        return TRUE;
    }
    return FALSE;
}

static const BYTE* BinData(PMDATA_INF a, INT n, INT i, INT* sizeOut)
{
    const BYTE* data = NULL;
    INT size = 0;
    if (!ProbeBin(a, n, i, &data, &size, NULL, NULL, NULL, NULL))
        return NULL;
    if (sizeOut) *sizeOut = size;
    return data;
}

static void SetBinResult(PMDATA_INF pRet, const void* data, INT size)
{
    pRet->m_dtDataType = SDT_BIN;
    pRet->m_pBin = NULL;
    if (data == NULL || size <= 0)
        return;

    BYTE* p = (BYTE*)SysAlloc(sizeof(INT) * 2 + (size_t)size);
    if (p == NULL)
        return;
    *(INT*)p = 1;
    *(INT*)(p + sizeof(INT)) = size;
    memcpy(p + sizeof(INT) * 2, data, (size_t)size);
    pRet->m_pBin = p;
}

static void SetTextResult(PMDATA_INF pRet, const char* data, INT size)
{
    pRet->m_dtDataType = SDT_TEXT;
    pRet->m_pText = NULL;
    if (size < 0)
        size = 0;

    char* p = (char*)SysAlloc((size_t)size + 1);
    if (p == NULL)
        return;
    if (data != NULL && size > 0)
        memcpy(p, data, (size_t)size);
    p[size] = 0;
    pRet->m_pText = p;
}

// 发一次同步工作请求，并把结果/错误转成 E 的返回值。
static void RunWork(PMDATA_INF pRet, BinWorkRequest* req, BOOL asBin)
{
    req->utf8 = g_utf8Mode ? 1 : 0;

    if (!BridgeWork(req))
    {
        SetLastErrorText("WPF 桥未就绪（设计期或初始化失败）");
        if (asBin) SetBinResult(pRet, NULL, 0);
        else SetTextResult(pRet, "", 0);
        return;
    }

    g_lastCount = req->count;
    if (req->result != 0)
    {
        SetLastErrorText(req->error[0] ? req->error : "处理失败");
        if (asBin) SetBinResult(pRet, NULL, 0);
        else SetTextResult(pRet, "", 0);
    }
    else
    {
        g_lastError[0] = 0;
        if (asBin)
            SetBinResult(pRet, (const void*)req->outPtr, req->outSize);
        else
            SetTextResult(pRet, (const char*)req->outPtr, req->outSize);
    }

    if (req->outPtr != 0)
        LocalFree((HLOCAL)req->outPtr);
    req->outPtr = 0;
}

extern "C" void __cdecl Cmd_ZlibCompress(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT size = 0;
    const BYTE* data = BinData(a, n, 0, &size);
    if (data == NULL)
    {
        SetLastErrorText("数据为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 1;
    req.inPtr = (UINT_PTR)data;
    req.inSize = size;
    RunWork(pRet, &req, TRUE);
}

extern "C" void __cdecl Cmd_ZlibUncompress(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT size = 0;
    const BYTE* data = BinData(a, n, 0, &size);
    if (data == NULL)
    {
        SetLastErrorText("数据为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 2;
    req.inPtr = (UINT_PTR)data;
    req.inSize = size;
    RunWork(pRet, &req, TRUE);
}

static INT ParseRegexFlags(const char* s)
{
    INT f = 0;
    for (; s != NULL && *s != 0; s++)
    {
        switch (*s)
        {
        case 'i': case 'I': f |= 1; break;   // 忽略大小写
        case 'm': case 'M': f |= 2; break;   // 多行：^ $ 匹配每行
        case 's': case 'S': f |= 4; break;   // 单行：. 也匹配换行
        case 'x': case 'X': f |= 8; break;   // 忽略模式里的空白
        }
    }
    return f;
}

extern "C" void __cdecl Cmd_RegexReplace(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* text = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : NULL;
    const char* pattern = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : NULL;
    const char* replacement = (n > 2 && a[2].m_pText != NULL) ? a[2].m_pText : "";
    const char* flags = (n > 3 && a[3].m_pText != NULL) ? a[3].m_pText : "";

    if (text == NULL || pattern == NULL || pattern[0] == 0)
    {
        SetLastErrorText("文本或模式为空");
        SetTextResult(pRet, "", 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 3;
    req.inPtr = (UINT_PTR)text;
    req.inSize = (INT)strlen(text);
    req.patPtr = (UINT_PTR)pattern;
    req.patSize = (INT)strlen(pattern);
    req.repPtr = (UINT_PTR)replacement;
    req.repSize = (INT)strlen(replacement);
    req.regexFlags = ParseRegexFlags(flags);
    RunWork(pRet, &req, FALSE);
}

// 正则提取：把每处匹配（或指定分组）用换行拼成一段文本返回。
extern "C" void __cdecl Cmd_RegexExtract(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* text = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : NULL;
    const char* pattern = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : NULL;
    const char* group = (n > 2 && a[2].m_pText != NULL) ? a[2].m_pText : "";
    const char* flags = (n > 3 && a[3].m_pText != NULL) ? a[3].m_pText : "";

    if (text == NULL || pattern == NULL || pattern[0] == 0)
    {
        SetLastErrorText("文本或模式为空");
        SetTextResult(pRet, "", 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 5;
    req.inPtr = (UINT_PTR)text;
    req.inSize = (INT)strlen(text);
    req.patPtr = (UINT_PTR)pattern;
    req.patSize = (INT)strlen(pattern);
    req.repPtr = (UINT_PTR)group;
    req.repSize = (INT)strlen(group);
    req.regexFlags = ParseRegexFlags(flags);
    RunWork(pRet, &req, FALSE);
}

extern "C" void __cdecl Cmd_LastError(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    SetTextResult(pRet, g_lastError, (INT)strlen(g_lastError));
}

extern "C" void __cdecl Cmd_LastMatchCount(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    pRet->m_int = g_lastCount;
    pRet->m_dtDataType = SDT_INT;
}

// 诊断：报告字节集两种布局的解读 + 实际采用的前 N 字节十六进制。
extern "C" void __cdecl Cmd_DataHead(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    char out[340];
    int pos = 0;
    out[0] = 0;

    const BYTE* data = NULL;
    INT size = 0;
    INT refA = 0, lenA = 0, refB = 0, lenB = 0;
    BOOL ok = ProbeBin(a, n, 0, &data, &size, &refA, &lenA, &refB, &lenB);

    INT want = (n > 1 && a[1].m_int > 0) ? a[1].m_int : 8;
    if (want > 32)
        want = 32;

    pos += wsprintfA(out + pos, "A(ref=%d,len=%d) B(ref=%d,len=%d) ", refA, lenA, refB, lenB);
    if (!ok)
    {
        pos += wsprintfA(out + pos, "| 无法确定布局");
        SetTextResult(pRet, out, pos);
        return;
    }

    pos += wsprintfA(out + pos, "| 采用len=%d head=", size);
    INT total = size < want ? size : want;
    for (INT i = 0; i < total && pos < 300; i++)
        pos += wsprintfA(out + pos, "%02X ", data[i]);
    SetTextResult(pRet, out, pos);
}
// ---------------------------------------------------------------------------
// WPF_网页访问：模拟浏览器抓取（托管侧 HttpWebRequest）
static INT  g_lastHttpStatus = 0;
static char g_lastHttpError[1024] = { 0 };

static void SetHttpError(const char* utf8)
{
    if (g_utf8Mode)
    {
        strncpy_s(g_lastHttpError, sizeof(g_lastHttpError), utf8 ? utf8 : "", _TRUNCATE);
        return;
    }
    g_lastHttpError[0] = 0;
    if (utf8 == NULL || utf8[0] == 0)
        return;
    WCHAR w[512] = { 0 };
    if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, 512) <= 0)
        return;
    WideCharToMultiByte(936, 0, w, -1, g_lastHttpError, sizeof(g_lastHttpError), NULL, NULL);
}

extern "C" void __cdecl Cmd_WebFetch(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* url = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : NULL;
    const char* headers = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : "";
    INT timeout = (n > 2 && a[2].m_int > 0) ? a[2].m_int : 0;

    g_lastHttpStatus = 0;
    g_lastHttpError[0] = 0;

    if (url == NULL || url[0] == 0)
    {
        SetHttpError("网址为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 4;
    req.utf8 = g_utf8Mode ? 1 : 0;
    req.inPtr = (UINT_PTR)url;
    req.inSize = (INT)strlen(url);
    req.patPtr = (UINT_PTR)headers;
    req.patSize = (INT)strlen(headers);
    req.timeoutMs = timeout;

    if (!BridgeWork(&req))
    {
        SetHttpError("WPF 桥未就绪（设计期或初始化失败）");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    g_lastHttpStatus = req.count;
    if (req.result != 0)
    {
        SetHttpError(req.error[0] ? req.error : "访问失败");
        SetBinResult(pRet, NULL, 0);
    }
    else
    {
        SetBinResult(pRet, (const void*)req.outPtr, req.outSize);
    }

    if (req.outPtr != 0)
        LocalFree((HLOCAL)req.outPtr);
    req.outPtr = 0;
}

extern "C" void __cdecl Cmd_WebStatus(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    pRet->m_int = g_lastHttpStatus;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_WebError(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    SetTextResult(pRet, g_lastHttpError, (INT)strlen(g_lastHttpError));
}

// WPF_拆段文本：把“4 字节段头 + 多段 GBK XML（段间 5 字节二进制标记）”拆成纯文本。
extern "C" void __cdecl Cmd_SplitConfig(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT size = 0;
    const BYTE* data = BinData(a, n, 0, &size);
    if (data == NULL || size <= 0)
    {
        SetTextResult(pRet, "", 0);
        return;
    }

    int start = 0;
    if (size > 8 && data[0] != '<' && data[4] == '<')
        start = 4;   // 跳过 4 字节段头

    BYTE* buf = (BYTE*)SysAlloc((size_t)size + 4096);
    if (buf == NULL)
    {
        SetTextResult(pRet, "", 0);
        return;
    }

    int o = 0;
    for (int i = start; i < size; )
    {
        if (data[i] == 0x0B && i + 5 < size && data[i + 5] == '<')
        {
            buf[o++] = '\r';
            buf[o++] = '\n';
            i += 5;
            continue;
        }
        buf[o++] = data[i++];
    }
    buf[o] = 0;

    // 洛克 *.config 的正文是 UTF-8：UTF-8 模式原样返回；GBK 模式转成 GBK
    if (g_utf8Mode)
    {
        SetTextResult(pRet, (const char*)buf, o);
        SysFree(buf);
        return;
    }

    int wlen = MultiByteToWideChar(CP_UTF8, 0, (const char*)buf, o, NULL, 0);
    if (wlen <= 0)
    {
        SetTextResult(pRet, "", 0);
        SysFree(buf);
        return;
    }
    WCHAR* w = (WCHAR*)SysAlloc(sizeof(WCHAR) * (wlen + 1));
    if (w == NULL)
    {
        SetTextResult(pRet, "", 0);
        SysFree(buf);
        return;
    }
    MultiByteToWideChar(CP_UTF8, 0, (const char*)buf, o, w, wlen);
    int glen = WideCharToMultiByte(936, 0, w, wlen, NULL, 0, NULL, NULL);
    char* gb = (char*)SysAlloc((size_t)(glen > 0 ? glen : 0) + 1);
    if (gb != NULL)
    {
        WideCharToMultiByte(936, 0, w, wlen, gb, glen, NULL, NULL);
        gb[glen] = 0;
        SetTextResult(pRet, gb, glen);
        SysFree(gb);
    }
    else
    {
        SetTextResult(pRet, "", 0);
    }
    SysFree(w);
    SysFree(buf);
}

// ---------------------------------------------------------------------------
// 傻瓜式“占位符”文本操作：模板里用【】标出要处理的部分（也支持 {{}} / [[]]）
typedef struct
{
    const char* pre;
    size_t      preLen;
    const char* post;
    size_t      postLen;
} ContentTemplate;

static BOOL ParseContentTemplate(const char* tpl, ContentTemplate* ct)
{
    // 占位符：中文【】、ASCII {{}}、[[]]；GBK / UTF-8 两种字节形式都认
    static const char* marks[] = { "\xA1\xBE\xA1\xBF", "\xE3\x80\x90\xE3\x80\x91", "{{}}", "[[]]" };
    if (tpl == NULL || ct == NULL)
        return FALSE;
    for (int i = 0; i < 4; i++)
    {
        const char* m = strstr(tpl, marks[i]);
        if (m != NULL)
        {
            ct->pre = tpl;
            ct->preLen = (size_t)(m - tpl);
            ct->post = m + strlen(marks[i]);
            ct->postLen = strlen(ct->post);
            return TRUE;
        }
    }
    return FALSE;
}

extern "C" void __cdecl Cmd_ContentGetAll(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ContentGet(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* text = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : "";
    const char* tpl = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : "";
    INT index = (n > 2 && a[2].m_int >= 0) ? a[2].m_int : 1;   // 0=全部，>0=第N个

    ContentTemplate ct;
    if (!ParseContentTemplate(tpl, &ct))
    {
        SetLastErrorText("模板里没有占位符（用【】标出要取的部分，例如 name=\"【】\"）");
        SetTextResult(pRet, "", 0);
        return;
    }

    if (index == 0)
    {
        Cmd_ContentGetAll(pRet, n, a);   // 序号 0 = 全部
        return;
    }
    const char* p = text;
    INT found = 0;
    while (p != NULL && *p != 0)
    {
        const char* s = strstr(p, ct.pre);
        if (s == NULL)
            break;
        size_t astart = (size_t)(s - text) + ct.preLen;
        const char* e = ct.postLen ? strstr(text + astart, ct.post) : NULL;
        size_t bend = e ? (size_t)(e - text) : strlen(text);
        if (++found == index)
        {
            SetTextResult(pRet, text + astart, (INT)(bend - astart));
            g_lastCount = found;
            return;
        }
        p = (ct.postLen && e != NULL) ? e + ct.postLen : NULL;
    }

    g_lastCount = 0;
    SetLastErrorText("没有找到匹配的模板");
    SetTextResult(pRet, "", 0);
}

extern "C" void __cdecl Cmd_ContentGetAll(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* text = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : "";
    const char* tpl = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : "";
    size_t len = strlen(text);

    ContentTemplate ct;
    if (!ParseContentTemplate(tpl, &ct))
    {
        SetLastErrorText("模板里没有占位符（用【】标出要取的部分）");
        SetTextResult(pRet, "", 0);
        return;
    }

    char* buf = (char*)SysAlloc(len * 2 + 32);
    if (buf == NULL)
    {
        SetTextResult(pRet, "", 0);
        return;
    }
    size_t o = 0;
    INT found = 0;
    const char* p = text;
    while (p != NULL && *p != 0)
    {
        const char* s = strstr(p, ct.pre);
        if (s == NULL)
            break;
        size_t astart = (size_t)(s - text) + ct.preLen;
        const char* e = ct.postLen ? strstr(text + astart, ct.post) : NULL;
        size_t bend = e ? (size_t)(e - text) : len;
        if (found > 0)
        {
            buf[o++] = '\r';
            buf[o++] = '\n';
        }
        size_t seg = bend - astart;
        memcpy(buf + o, text + astart, seg);
        o += seg;
        found++;
        p = (ct.postLen && e != NULL) ? e + ct.postLen : NULL;
    }
    buf[o] = 0;
    g_lastCount = found;
    if (found == 0)
        SetLastErrorText("没有找到匹配的模板");
    SetTextResult(pRet, buf, (INT)o);
    SysFree(buf);
}

extern "C" void __cdecl Cmd_ContentReplace(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* text = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : "";
    const char* tpl = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : "";
    const char* value = (n > 2 && a[2].m_pText != NULL) ? a[2].m_pText : "";
    INT times = (n > 3 && a[3].m_int > 0) ? a[3].m_int : 0;   // 0=全部
    size_t len = strlen(text);
    size_t vlen = strlen(value);

    ContentTemplate ct;
    if (!ParseContentTemplate(tpl, &ct))
    {
        SetLastErrorText("模板里没有占位符（用【】标出要替换的部分，例如 name=\"【】\"）");
        SetTextResult(pRet, text, (INT)len);
        return;
    }

    // 先数一遍，确定输出上限
    INT occ = 0;
    const char* p = text;
    while (p != NULL && *p != 0)
    {
        const char* s = strstr(p, ct.pre);
        if (s == NULL)
            break;
        size_t astart = (size_t)(s - text) + ct.preLen;
        const char* e = ct.postLen ? strstr(text + astart, ct.post) : NULL;
        occ++;
        p = (ct.postLen && e != NULL) ? e + ct.postLen : NULL;
    }
    INT limit = (times > 0 && times < occ) ? times : occ;

    char* buf = (char*)SysAlloc(len + (size_t)limit * vlen + 32);
    if (buf == NULL)
    {
        SetTextResult(pRet, "", 0);
        return;
    }

    size_t o = 0;
    size_t copied = 0;
    INT done = 0;
    p = text;
    while (p != NULL && *p != 0 && done < limit)
    {
        const char* s = strstr(p, ct.pre);
        if (s == NULL)
            break;
        size_t preStart = (size_t)(s - text);
        size_t astart = preStart + ct.preLen;
        const char* e = ct.postLen ? strstr(text + astart, ct.post) : NULL;
        size_t bend = e ? (size_t)(e - text) : len;
        memcpy(buf + o, text + copied, preStart + ct.preLen - copied);
        o += preStart + ct.preLen - copied;
        memcpy(buf + o, value, vlen);
        o += vlen;
        copied = bend;
        done++;
        p = (ct.postLen && e != NULL) ? e + ct.postLen : NULL;
        if (ct.postLen == 0)
            break;
    }
    memcpy(buf + o, text + copied, len - copied);
    o += len - copied;
    buf[o] = 0;

    g_lastCount = done;
    if (done == 0)
        SetLastErrorText("没有找到匹配的模板");
    SetTextResult(pRet, buf, (INT)o);
    SysFree(buf);
}
static const BYTE* FindBytes(const BYTE* hay, size_t hlen, const char* needle, size_t nlen)
{
    if (needle == NULL || nlen == 0 || hlen < nlen)
        return NULL;
    for (size_t i = 0; i + nlen <= hlen; i++)
    {
        if (hay[i] == (BYTE)needle[0] && memcmp(hay + i, needle, nlen) == 0)
            return hay + i;
    }
    return NULL;
}
// 字节集替换：用「前标签字节集 + 后标签字节集」定位，替换两者之间的内容。
// 全部按字节处理：标签/新值都由调用方决定编码（UTF-8 场景直接传 转换为UTF8 的结果）。
extern "C" void __cdecl Cmd_BinReplace(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT size = 0;
    const BYTE* data = BinData(a, n, 0, &size);

    INT preLen = 0, postLen = 0, vlen = 0;
    const BYTE* pre = BinData(a, n, 1, &preLen);
    const BYTE* post = BinData(a, n, 2, &postLen);
    const BYTE* value = BinData(a, n, 3, &vlen);
    INT times = (n > 4 && a[4].m_int > 0) ? a[4].m_int : 0;   // 0=全部

    if (data == NULL || size <= 0)
    {
        SetLastErrorText("字节集为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }
    if (pre == NULL || preLen <= 0)
    {
        SetLastErrorText("前标签为空");
        SetBinResult(pRet, data, size);
        return;
    }

    // 第一遍：数出“前标签 + 后面能找到后标签”的组数
    INT occ = 0;
    size_t pos = 0;
    while (pos < (size_t)size)
    {
        const BYTE* s = FindBytes(data + pos, (size_t)size - pos, (const char*)pre, (size_t)preLen);
        if (s == NULL)
            break;
        size_t astart = (size_t)(s - data) + (size_t)preLen;
        if (astart > (size_t)size)
            break;
        const BYTE* e = (postLen > 0)
            ? FindBytes(data + astart, (size_t)size - astart, (const char*)post, (size_t)postLen)
            : NULL;
        if (postLen > 0 && e == NULL)
            break;                       // 前标签有了但后标签找不到：不再替换
        occ++;
        pos = (postLen > 0) ? (size_t)(e - data) + (size_t)postLen : (size_t)size;
    }

    if (occ == 0)
    {
        SetLastErrorText("没有找到匹配的前后标签");
        g_lastCount = 0;
        SetBinResult(pRet, data, size);   // 原样返回
        return;
    }

    INT limit = (times > 0 && times < occ) ? times : occ;
    BYTE* out = (BYTE*)SysAlloc((size_t)size + (size_t)limit * (size_t)vlen + 32);
    if (out == NULL)
    {
        SetBinResult(pRet, NULL, 0);
        return;
    }

    size_t o = 0;
    size_t copied = 0;
    INT done = 0;
    pos = 0;
    while (pos < (size_t)size && done < limit)
    {
        const BYTE* s = FindBytes(data + pos, (size_t)size - pos, (const char*)pre, (size_t)preLen);
        if (s == NULL)
            break;
        size_t preStart = (size_t)(s - data);
        size_t astart = preStart + (size_t)preLen;
        const BYTE* e = (postLen > 0)
            ? FindBytes(data + astart, (size_t)size - astart, (const char*)post, (size_t)postLen)
            : NULL;
        if (postLen > 0 && e == NULL)
            break;                       // 后标签找不到：剩下的原样保留

        size_t postStart = (postLen > 0) ? (size_t)(e - data) : (size_t)size;

        memcpy(out + o, data + copied, preStart + (size_t)preLen - copied);
        o += preStart + (size_t)preLen - copied;
        if (vlen > 0 && value != NULL)
        {
            memcpy(out + o, value, (size_t)vlen);
            o += (size_t)vlen;
        }
        copied = postStart;
        done++;
        pos = (postLen > 0) ? postStart + (size_t)postLen : (size_t)size;
    }
    memcpy(out + o, data + copied, (size_t)size - copied);
    o += (size_t)size - copied;

    g_lastCount = done;
    if (done == 0)
        SetLastErrorText("没有找到匹配的前后标签");
    SetBinResult(pRet, out, (INT)o);
    SysFree(out);
}
// 自检：不返回文本/字节集，避免受分配影响。bit0=有回调 bit1=可分配内存 bit8..15=构建号低8位
extern "C" void __cdecl Cmd_SelfCheck(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    INT v = 0;
    if (g_notifySys != NULL)
        v |= 1;
    void* probe = SysAlloc(16);
    if (probe != NULL)
    {
        v |= 2;
        SysFree(probe);
    }
    v |= ((ELWP_BUILD & 0xFF) << 8);
    pRet->m_int = v;
    pRet->m_dtDataType = SDT_INT;
}

// 自检2：返回最近一次文本分配操作的指针（0=失败）
extern "C" void __cdecl Cmd_SelfCheckPtr(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    void* probe = SysAlloc(64);
    pRet->m_int = (INT)(INT_PTR)probe;
    pRet->m_dtDataType = SDT_INT;
    if (probe != NULL)
        SysFree(probe);
}